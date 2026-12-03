/*
 * Provenance & Status Notice (Local Hardening Workbench Copy):
 * - Original source submitted via team chat by Abraham (blackbox_imu_sensors).
 * - Authorship split between Abraham and Dzikra remains unconfirmed.
 * - License and public repository publication authorization are pending.
 * - Do NOT assign an MIT license or publish without explicit contributor approval.
 */

#include "blackbox_imu_spi.h"

#include <string.h>
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "bb_imu_spi";

/* Peta Register ADXL345 */
#define ADXL345_REG_DEVID           0x00
#define ADXL345_REG_BW_RATE         0x2C
#define ADXL345_REG_POWER_CTL       0x2D
#define ADXL345_REG_DATA_FORMAT     0x31
#define ADXL345_REG_DATAX0          0x32

/* Bit Framing SPI ADXL345 */
#define ADXL345_SPI_READ_BIT        0x80
#define ADXL345_SPI_MULTI_BYTE_BIT  0x40

/* Nilai Konfigurasi Register */
#define ADXL345_EXPECTED_DEVID      0xE5
#define ADXL345_RATE_100HZ          0x0A  /* Output Data Rate = 100 Hz */
#define ADXL345_MEASURE_MODE        0x08  /* Aktifkan mode pengukuran */
#define ADXL345_FORMAT_FULLRES_16G  0x0B  /* FULL_RES = 1 (3.90625 mg/LSB), Range = +-16g */

#define ADXL345_MAX_REG_BURST_LEN   16U
#define ADXL345_DMA_BUF_SIZE        20U

static spi_device_handle_t s_spi_dev = NULL;
static spi_host_device_t s_host_id = SPI3_HOST;
static bool s_bus_owned = false;
static bool s_initialized = false;

/*
 * Static 4-byte-aligned DMA-capable buffers avoid per-sample heap bounce-buffer
 * allocations in ESP-IDF v5.4.4 `spi_master.c` when DMA is active.
 * Safe under the driver's single-task ownership contract.
 */
static DMA_ATTR uint8_t s_spi_tx_buf[ADXL345_DMA_BUF_SIZE];
static DMA_ATTR uint8_t s_spi_rx_buf[ADXL345_DMA_BUF_SIZE];

static bool adxl345_pins_unique(gpio_num_t mosi, gpio_num_t miso, gpio_num_t sclk, gpio_num_t cs)
{
    return (mosi != miso) && (mosi != sclk) && (mosi != cs) &&
           (miso != sclk) && (miso != cs) && (sclk != cs);
}

static esp_err_t adxl345_write_reg(uint8_t reg, uint8_t value)
{
    s_spi_tx_buf[0] = (uint8_t)(reg & 0x3FU);
    s_spi_tx_buf[1] = value;

    spi_transaction_t trans;
    memset(&trans, 0, sizeof(trans));
    trans.length = 16;
    trans.tx_buffer = s_spi_tx_buf;

    return spi_device_polling_transmit(s_spi_dev, &trans);
}

static esp_err_t adxl345_read_regs(uint8_t start_reg, uint8_t *rx_data, size_t len)
{
    if (rx_data == NULL || len == 0U || len > ADXL345_MAX_REG_BURST_LEN) {
        return ESP_ERR_INVALID_ARG;
    }

    const size_t total_bytes = len + 1U;
    memset(s_spi_tx_buf, 0, total_bytes);
    memset(s_spi_rx_buf, 0, total_bytes);

    uint8_t cmd = (uint8_t)(start_reg & 0x3FU) | ADXL345_SPI_READ_BIT;
    if (len > 1U) {
        cmd |= ADXL345_SPI_MULTI_BYTE_BIT;
    }
    s_spi_tx_buf[0] = cmd;

    spi_transaction_t trans;
    memset(&trans, 0, sizeof(trans));
    trans.length = total_bytes * 8U;
    trans.tx_buffer = s_spi_tx_buf;
    trans.rx_buffer = s_spi_rx_buf;

    esp_err_t err = spi_device_polling_transmit(s_spi_dev, &trans);
    if (err == ESP_OK) {
        memcpy(rx_data, &s_spi_rx_buf[1], len);
    }
    return err;
}

static void adxl345_rollback_init(void)
{
    if (s_spi_dev != NULL) {
        (void)spi_bus_remove_device(s_spi_dev);
        s_spi_dev = NULL;
    }
    if (s_bus_owned) {
        (void)spi_bus_free(s_host_id);
        s_bus_owned = false;
    }
    s_initialized = false;
}

esp_err_t bb_adxl345_init(const bb_adxl345_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (cfg->host_id != SPI2_HOST && cfg->host_id != SPI3_HOST) {
        ESP_LOGE(TAG, "Host SPI tidak didukung: %d", (int)cfg->host_id);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->clock_speed_hz < BB_ADXL345_SPI_MIN_CLOCK_HZ ||
        cfg->clock_speed_hz > BB_ADXL345_SPI_MAX_CLOCK_HZ) {
        ESP_LOGE(TAG, "Clock SPI ADXL345 di luar rentang (%d Hz; harus %d..%d Hz)",
                 cfg->clock_speed_hz, BB_ADXL345_SPI_MIN_CLOCK_HZ, BB_ADXL345_SPI_MAX_CLOCK_HZ);
        return ESP_ERR_INVALID_ARG;
    }
    if (!GPIO_IS_VALID_OUTPUT_GPIO(cfg->cs_io_num)) {
        ESP_LOGE(TAG, "Pin CS ADXL345 tidak valid: %d", (int)cfg->cs_io_num);
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->manage_spi_bus) {
        if (!GPIO_IS_VALID_OUTPUT_GPIO(cfg->mosi_io_num) ||
            !GPIO_IS_VALID_GPIO(cfg->miso_io_num) ||
            !GPIO_IS_VALID_OUTPUT_GPIO(cfg->sclk_io_num)) {
            ESP_LOGE(TAG, "Pin MOSI/MISO/SCLK ADXL345 tidak valid");
            return ESP_ERR_INVALID_ARG;
        }
        if (!adxl345_pins_unique(cfg->mosi_io_num, cfg->miso_io_num,
                                 cfg->sclk_io_num, cfg->cs_io_num)) {
            ESP_LOGE(TAG, "Konflik pin GPIO SPI ADXL345 (duplikasi pin terdeteksi)");
            return ESP_ERR_INVALID_ARG;
        }
    }

    s_host_id = cfg->host_id;
    s_bus_owned = false;

    if (cfg->manage_spi_bus) {
        spi_bus_config_t bus_cfg;
        memset(&bus_cfg, 0, sizeof(bus_cfg));
        bus_cfg.mosi_io_num = cfg->mosi_io_num;
        bus_cfg.miso_io_num = cfg->miso_io_num;
        bus_cfg.sclk_io_num = cfg->sclk_io_num;
        bus_cfg.quadwp_io_num = -1;
        bus_cfg.quadhd_io_num = -1;
        bus_cfg.max_transfer_sz = 64;

        esp_err_t err = spi_bus_initialize(s_host_id, &bus_cfg, SPI_DMA_CH_AUTO);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Gagal init bus SPI (%s)", esp_err_to_name(err));
            return err;
        }
        s_bus_owned = true;
    }

    spi_device_interface_config_t dev_cfg;
    memset(&dev_cfg, 0, sizeof(dev_cfg));
    dev_cfg.clock_speed_hz = cfg->clock_speed_hz;
    dev_cfg.mode = 3; /* ADXL345 wajib SPI Mode 3 (CPOL=1, CPHA=1) */
    dev_cfg.spics_io_num = cfg->cs_io_num;
    dev_cfg.queue_size = 1;

    esp_err_t err = spi_bus_add_device(s_host_id, &dev_cfg, &s_spi_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Gagal tambah device ADXL345 ke SPI (%s)", esp_err_to_name(err));
        adxl345_rollback_init();
        return err;
    }

    /* Verifikasi DEVID = 0xE5 */
    uint8_t devid = 0;
    err = adxl345_read_regs(ADXL345_REG_DEVID, &devid, 1);
    if (err != ESP_OK || devid != ADXL345_EXPECTED_DEVID) {
        ESP_LOGE(TAG, "ADXL345 tidak terdeteksi! DEVID=0x%02X (harapan 0xE5), err=%s",
                 devid, esp_err_to_name(err));
        adxl345_rollback_init();
        return (err != ESP_OK) ? err : ESP_ERR_NOT_FOUND;
    }

    /* Konfigurasi ADXL345: Full-Res +-16g, Rate 100Hz, dan mulai pengukuran */
    err = adxl345_write_reg(ADXL345_REG_DATA_FORMAT, ADXL345_FORMAT_FULLRES_16G);
    if (err == ESP_OK) {
        err = adxl345_write_reg(ADXL345_REG_BW_RATE, ADXL345_RATE_100HZ);
    }
    if (err == ESP_OK) {
        err = adxl345_write_reg(ADXL345_REG_POWER_CTL, ADXL345_MEASURE_MODE);
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Gagal konfigurasi register ADXL345 (%s)", esp_err_to_name(err));
        adxl345_rollback_init();
        return err;
    }

    s_initialized = true;
    ESP_LOGI(TAG, "ADXL345 SPI siap (CS=GPIO%d, %d Hz, 100Hz, Full-Res +-16g)",
             (int)cfg->cs_io_num, cfg->clock_speed_hz);
    return ESP_OK;
}

esp_err_t bb_adxl345_deinit(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    /* Best-effort kembali ke mode standby sebelum melepas */
    esp_err_t standby_err = adxl345_write_reg(ADXL345_REG_POWER_CTL, 0x00);
    if (standby_err != ESP_OK) {
        ESP_LOGW(TAG, "Gagal mengembalikan ADXL345 ke standby (%s)", esp_err_to_name(standby_err));
    }

    esp_err_t rm_err = ESP_OK;
    esp_err_t free_err = ESP_OK;

    if (s_spi_dev != NULL) {
        rm_err = spi_bus_remove_device(s_spi_dev);
        s_spi_dev = NULL;
    }
    if (s_bus_owned) {
        free_err = spi_bus_free(s_host_id);
        s_bus_owned = false;
    }

    s_initialized = false;
    return (rm_err != ESP_OK) ? rm_err : free_err;
}

esp_err_t bb_adxl345_read_sample(bb_adxl345_sample_t *out_sample)
{
    if (out_sample == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    int64_t now_us = esp_timer_get_time();
    if (now_us < 0) {
        ESP_LOGE(TAG, "Timestamp timer tidak valid: %lld", (long long)now_us);
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t raw[6] = {0};
    esp_err_t err = adxl345_read_regs(ADXL345_REG_DATAX0, raw, sizeof(raw));
    if (err != ESP_OK) {
        return err;
    }

    /* ADXL345 menggunakan format Little-Endian (LSB dulu, lalu MSB) */
    int16_t raw_x = (int16_t)(((uint16_t)raw[1] << 8) | (uint16_t)raw[0]);
    int16_t raw_y = (int16_t)(((uint16_t)raw[3] << 8) | (uint16_t)raw[2]);
    int16_t raw_z = (int16_t)(((uint16_t)raw[5] << 8) | (uint16_t)raw[4]);

    /* Mode FULL_RES memiliki sensitivitas 256 LSB/g (1 LSB = 1000/256 mg = 3.90625 mg) */
    out_sample->timestamp_us = now_us;
    out_sample->accel_x_mg = (int32_t)(((int64_t)raw_x * 1000) / 256);
    out_sample->accel_y_mg = (int32_t)(((int64_t)raw_y * 1000) / 256);
    out_sample->accel_z_mg = (int32_t)(((int64_t)raw_z * 1000) / 256);

    return ESP_OK;
}

esp_err_t bb_adxl345_self_test(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t devid = 0;
    esp_err_t err = adxl345_read_regs(ADXL345_REG_DEVID, &devid, 1);
    if (err != ESP_OK) {
        return err;
    }
    if (devid != ADXL345_EXPECTED_DEVID) {
        ESP_LOGE(TAG, "Self-test komunikasi gagal: DEVID=0x%02X (harapan 0xE5)", devid);
        return ESP_ERR_INVALID_RESPONSE;
    }

    bb_adxl345_sample_t sample;
    return bb_adxl345_read_sample(&sample);
}
