/*
 * Provenance & Status Notice (Local Hardening Workbench Copy):
 * - Original source submitted via team chat by Abraham (blackbox_imu_sensors).
 * - Authorship split between Abraham and Dzikra remains unconfirmed.
 * - License and public repository publication authorization are pending.
 * - Do NOT assign an MIT license or publish without explicit contributor approval.
 */

#include "blackbox_imu_i2c.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "bb_imu_i2c";

/* Peta Register MPU6050 */
#define MPU6050_REG_SMPLRT_DIV      0x19
#define MPU6050_REG_CONFIG          0x1A
#define MPU6050_REG_GYRO_CONFIG     0x1B
#define MPU6050_REG_ACCEL_CONFIG    0x1C
#define MPU6050_REG_ACCEL_XOUT_H    0x3B
#define MPU6050_REG_PWR_MGMT_1      0x6B
#define MPU6050_REG_WHO_AM_I        0x75

static i2c_master_bus_handle_t s_bus_handle = NULL;
static i2c_master_dev_handle_t s_dev_handle = NULL;
static bool s_bus_owned = false;
static bool s_initialized = false;
static uint32_t s_io_timeout_ms = BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS;

static int32_t s_accel_lsb_per_g = 4096;      /* Default +-8g */
static int32_t s_gyro_lsb_per_10dps = 655;    /* Default +-500 dps (65.5 LSB/dps) */

static void mpu6050_delay_ms(uint32_t delay_ms)
{
    TickType_t ticks = pdMS_TO_TICKS(delay_ms);
    vTaskDelay((ticks > 0U) ? ticks : (TickType_t)1U);
}

static bool is_valid_accel_range(bb_mpu6050_accel_range_t range)
{
    return (range == BB_MPU6050_ACCEL_2G) ||
           (range == BB_MPU6050_ACCEL_4G) ||
           (range == BB_MPU6050_ACCEL_8G) ||
           (range == BB_MPU6050_ACCEL_16G);
}

static bool is_valid_gyro_range(bb_mpu6050_gyro_range_t range)
{
    return (range == BB_MPU6050_GYRO_250DPS) ||
           (range == BB_MPU6050_GYRO_500DPS) ||
           (range == BB_MPU6050_GYRO_1000DPS) ||
           (range == BB_MPU6050_GYRO_2000DPS);
}

static bool is_valid_i2c_port(i2c_port_num_t port)
{
#if defined(SOC_HP_I2C_NUM) && (SOC_HP_I2C_NUM >= 2)
    return (port == I2C_NUM_0) || (port == I2C_NUM_1);
#else
    return (port == I2C_NUM_0);
#endif
}

static esp_err_t mpu6050_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t payload[2] = { reg, value };
    return i2c_master_transmit(s_dev_handle, payload, sizeof(payload), (int)s_io_timeout_ms);
}

static esp_err_t mpu6050_read_regs(uint8_t start_reg, uint8_t *rx_data, size_t len)
{
    return i2c_master_transmit_receive(s_dev_handle, &start_reg, 1, rx_data, len, (int)s_io_timeout_ms);
}

static int32_t accel_range_to_lsb(bb_mpu6050_accel_range_t range)
{
    switch (range) {
        case BB_MPU6050_ACCEL_2G:  return 16384;
        case BB_MPU6050_ACCEL_4G:  return 8192;
        case BB_MPU6050_ACCEL_8G:  return 4096;
        case BB_MPU6050_ACCEL_16G: return 2048;
        default:                   return 4096;
    }
}

static int32_t gyro_range_to_lsb_x10(bb_mpu6050_gyro_range_t range)
{
    switch (range) {
        case BB_MPU6050_GYRO_250DPS:  return 1310; /* 131.0 LSB/dps */
        case BB_MPU6050_GYRO_500DPS:  return 655;  /*  65.5 LSB/dps */
        case BB_MPU6050_GYRO_1000DPS: return 328;  /*  32.8 LSB/dps */
        case BB_MPU6050_GYRO_2000DPS: return 164;  /*  16.4 LSB/dps */
        default:                      return 655;
    }
}

static void mpu6050_rollback_init(void)
{
    if (s_dev_handle != NULL) {
        (void)i2c_master_bus_rm_device(s_dev_handle);
        s_dev_handle = NULL;
    }
    if (s_bus_owned && s_bus_handle != NULL) {
        (void)i2c_del_master_bus(s_bus_handle);
        s_bus_owned = false;
    }
    s_bus_handle = NULL;
    s_initialized = false;
    s_io_timeout_ms = BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS;
}

esp_err_t bb_mpu6050_init(const bb_mpu6050_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (cfg->dev_addr != 0x68 && cfg->dev_addr != 0x69) {
        ESP_LOGE(TAG, "Alamat I2C MPU6050 harus 0x68 atau 0x69 (diberikan: 0x%02X)", cfg->dev_addr);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->scl_speed_hz < BB_MPU6050_I2C_MIN_CLOCK_HZ ||
        cfg->scl_speed_hz > BB_MPU6050_I2C_MAX_CLOCK_HZ) {
        ESP_LOGE(TAG, "Clock I2C MPU6050 di luar rentang (%lu Hz; harus %u..%u Hz)",
                 (unsigned long)cfg->scl_speed_hz,
                 (unsigned)BB_MPU6050_I2C_MIN_CLOCK_HZ,
                 (unsigned)BB_MPU6050_I2C_MAX_CLOCK_HZ);
        return ESP_ERR_INVALID_ARG;
    }
    if (!is_valid_accel_range(cfg->accel_range)) {
        ESP_LOGE(TAG, "Rentang akselerometer MPU6050 tidak valid: %d", (int)cfg->accel_range);
        return ESP_ERR_INVALID_ARG;
    }
    if (!is_valid_gyro_range(cfg->gyro_range)) {
        ESP_LOGE(TAG, "Rentang giroskop MPU6050 tidak valid: %d", (int)cfg->gyro_range);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->io_timeout_ms > BB_MPU6050_MAX_I2C_TIMEOUT_MS) {
        ESP_LOGE(TAG, "Timeout I2C MPU6050 melebihi batas (%lu ms > %u ms)",
                 (unsigned long)cfg->io_timeout_ms,
                 (unsigned)BB_MPU6050_MAX_I2C_TIMEOUT_MS);
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->manage_i2c_bus) {
        if (!is_valid_i2c_port(cfg->i2c_port)) {
            ESP_LOGE(TAG, "Port I2C tidak didukung: %d", (int)cfg->i2c_port);
            return ESP_ERR_INVALID_ARG;
        }
        if (!GPIO_IS_VALID_OUTPUT_GPIO(cfg->sda_io_num) ||
            !GPIO_IS_VALID_OUTPUT_GPIO(cfg->scl_io_num)) {
            ESP_LOGE(TAG, "Pin SDA/SCL MPU6050 tidak valid");
            return ESP_ERR_INVALID_ARG;
        }
        if (cfg->sda_io_num == cfg->scl_io_num) {
            ESP_LOGE(TAG, "Konflik pin SDA dan SCL MPU6050 (GPIO%d)", (int)cfg->sda_io_num);
            return ESP_ERR_INVALID_ARG;
        }
    } else {
        if (cfg->existing_bus == NULL) {
            ESP_LOGE(TAG, "existing_bus wajib diisi jika manage_i2c_bus = false");
            return ESP_ERR_INVALID_ARG;
        }
    }

    s_bus_owned = false;
    s_bus_handle = NULL;
    s_io_timeout_ms = (cfg->io_timeout_ms == 0U)
        ? BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS
        : cfg->io_timeout_ms;

    if (cfg->manage_i2c_bus) {
        i2c_master_bus_config_t bus_cfg;
        memset(&bus_cfg, 0, sizeof(bus_cfg));
        bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_cfg.i2c_port = cfg->i2c_port;
        bus_cfg.scl_io_num = cfg->scl_io_num;
        bus_cfg.sda_io_num = cfg->sda_io_num;
        bus_cfg.glitch_ignore_cnt = 7;
        bus_cfg.flags.enable_internal_pullup = true;

        esp_err_t err = i2c_new_master_bus(&bus_cfg, &s_bus_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Gagal membuat I2C master bus (%s)", esp_err_to_name(err));
            return err;
        }
        s_bus_owned = true;
    } else {
        s_bus_handle = cfg->existing_bus;
    }

    i2c_device_config_t dev_cfg;
    memset(&dev_cfg, 0, sizeof(dev_cfg));
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = cfg->dev_addr;
    dev_cfg.scl_speed_hz = cfg->scl_speed_hz;

    esp_err_t err = i2c_master_bus_add_device(s_bus_handle, &dev_cfg, &s_dev_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Gagal menambah MPU6050 ke bus I2C (%s)", esp_err_to_name(err));
        mpu6050_rollback_init();
        return err;
    }

    /* Cek WHO_AM_I wajib bernilai 0x68 */
    uint8_t who_am_i = 0;
    err = mpu6050_read_regs(MPU6050_REG_WHO_AM_I, &who_am_i, 1);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "MPU6050 tidak merespons di alamat 0x%02X (%s)",
                 cfg->dev_addr, esp_err_to_name(err));
        mpu6050_rollback_init();
        return err;
    }
    if (who_am_i != BB_MPU6050_EXPECTED_WHO_AM_I) {
        ESP_LOGE(TAG, "WHO_AM_I MPU6050 tidak cocok: 0x%02X (harapan 0x%02X)",
                 who_am_i, (unsigned)BB_MPU6050_EXPECTED_WHO_AM_I);
        mpu6050_rollback_init();
        return ESP_ERR_NOT_FOUND;
    }

    /* Bangunkan MPU6050 dari mode sleep & pilih PLL X-gyro sebagai clock referensi */
    err = mpu6050_write_reg(MPU6050_REG_PWR_MGMT_1, 0x01);
    if (err == ESP_OK) {
        /* Tunggu stabilisasi osilator/PLL (>= 30 ms per spesifikasi MPU6050) */
        mpu6050_delay_ms(BB_MPU6050_WAKEUP_DELAY_MS);
        /* DLPF_CFG = 3 (~44 Hz bandwidth -> rate internal 1 kHz) */
        err = mpu6050_write_reg(MPU6050_REG_CONFIG, 0x03);
    }
    if (err == ESP_OK) {
        /* Sample Rate = 1000 Hz / (1 + 9) = 100 Hz */
        err = mpu6050_write_reg(MPU6050_REG_SMPLRT_DIV, 9);
    }
    if (err == ESP_OK) {
        uint8_t gyro_cfg_reg = (uint8_t)((uint8_t)cfg->gyro_range << 3);
        err = mpu6050_write_reg(MPU6050_REG_GYRO_CONFIG, gyro_cfg_reg);
    }
    if (err == ESP_OK) {
        uint8_t accel_cfg_reg = (uint8_t)((uint8_t)cfg->accel_range << 3);
        err = mpu6050_write_reg(MPU6050_REG_ACCEL_CONFIG, accel_cfg_reg);
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Gagal konfigurasi register MPU6050 (%s)", esp_err_to_name(err));
        mpu6050_rollback_init();
        return err;
    }

    /* Tunggu 1 periode sampel (10 ms @ 100 Hz) agar sampel pertama stabil */
    mpu6050_delay_ms(BB_MPU6050_SETTLE_DELAY_MS);

    s_accel_lsb_per_g = accel_range_to_lsb(cfg->accel_range);
    s_gyro_lsb_per_10dps = gyro_range_to_lsb_x10(cfg->gyro_range);
    s_initialized = true;

    ESP_LOGI(TAG, "MPU6050 I2C siap (Addr=0x%02X, %lu Hz, 100Hz, WHO_AM_I=0x%02X)",
             cfg->dev_addr, (unsigned long)cfg->scl_speed_hz, who_am_i);
    return ESP_OK;
}

esp_err_t bb_mpu6050_deinit(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    /* Best-effort kembalikan ke mode sleep */
    esp_err_t sleep_err = mpu6050_write_reg(MPU6050_REG_PWR_MGMT_1, 0x40);
    if (sleep_err != ESP_OK) {
        ESP_LOGW(TAG, "Gagal mengembalikan MPU6050 ke sleep (%s)", esp_err_to_name(sleep_err));
    }

    esp_err_t rm_err = ESP_OK;
    esp_err_t del_err = ESP_OK;

    if (s_dev_handle != NULL) {
        rm_err = i2c_master_bus_rm_device(s_dev_handle);
        s_dev_handle = NULL;
    }
    if (s_bus_owned && s_bus_handle != NULL) {
        del_err = i2c_del_master_bus(s_bus_handle);
        s_bus_owned = false;
    }

    s_bus_handle = NULL;
    s_initialized = false;
    s_io_timeout_ms = BB_MPU6050_DEFAULT_I2C_TIMEOUT_MS;
    s_accel_lsb_per_g = 4096;
    s_gyro_lsb_per_10dps = 655;

    return (rm_err != ESP_OK) ? rm_err : del_err;
}

esp_err_t bb_mpu6050_read_sample(bb_mpu6050_sample_t *out_sample)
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

    /* Burst read 14 byte sekaligus: ACCEL(6) + TEMP(2) + GYRO(6) */
    uint8_t raw[14] = {0};
    esp_err_t err = mpu6050_read_regs(MPU6050_REG_ACCEL_XOUT_H, raw, sizeof(raw));
    if (err != ESP_OK) {
        return err;
    }

    /* MPU6050 menggunakan format Big-Endian (MSB dulu, lalu LSB) */
    int16_t raw_ax   = (int16_t)(((uint16_t)raw[0]  << 8) | (uint16_t)raw[1]);
    int16_t raw_ay   = (int16_t)(((uint16_t)raw[2]  << 8) | (uint16_t)raw[3]);
    int16_t raw_az   = (int16_t)(((uint16_t)raw[4]  << 8) | (uint16_t)raw[5]);
    int16_t raw_temp = (int16_t)(((uint16_t)raw[6]  << 8) | (uint16_t)raw[7]);
    int16_t raw_gx   = (int16_t)(((uint16_t)raw[8]  << 8) | (uint16_t)raw[9]);
    int16_t raw_gy   = (int16_t)(((uint16_t)raw[10] << 8) | (uint16_t)raw[11]);
    int16_t raw_gz   = (int16_t)(((uint16_t)raw[12] << 8) | (uint16_t)raw[13]);

    out_sample->timestamp_us = now_us;
    out_sample->accel_x_mg   = (int32_t)(((int64_t)raw_ax * 1000) / s_accel_lsb_per_g);
    out_sample->accel_y_mg   = (int32_t)(((int64_t)raw_ay * 1000) / s_accel_lsb_per_g);
    out_sample->accel_z_mg   = (int32_t)(((int64_t)raw_az * 1000) / s_accel_lsb_per_g);

    out_sample->gyro_x_mdps  = (int32_t)(((int64_t)raw_gx * 10000) / s_gyro_lsb_per_10dps);
    out_sample->gyro_y_mdps  = (int32_t)(((int64_t)raw_gy * 10000) / s_gyro_lsb_per_10dps);
    out_sample->gyro_z_mdps  = (int32_t)(((int64_t)raw_gz * 10000) / s_gyro_lsb_per_10dps);

    /* Rumus datasheet MPU6050: Temp(C) = raw_temp / 340.0 + 36.53 */
    out_sample->temp_c_x100  = (int16_t)(((int32_t)raw_temp * 100) / 340 + 3653);

    return ESP_OK;
}

esp_err_t bb_mpu6050_self_test(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t who_am_i = 0;
    esp_err_t err = mpu6050_read_regs(MPU6050_REG_WHO_AM_I, &who_am_i, 1);
    if (err != ESP_OK) {
        return err;
    }
    if (who_am_i != BB_MPU6050_EXPECTED_WHO_AM_I) {
        ESP_LOGE(TAG, "Self-test komunikasi gagal: WHO_AM_I=0x%02X (harapan 0x%02X)",
                 who_am_i, (unsigned)BB_MPU6050_EXPECTED_WHO_AM_I);
        return ESP_ERR_INVALID_RESPONSE;
    }

    bb_mpu6050_sample_t sample;
    return bb_mpu6050_read_sample(&sample);
}

bool bb_mpu6050_is_initialized(void)
{
    return s_initialized;
}

esp_err_t bb_mpu6050_set_io_timeout_ms(uint32_t timeout_ms)
{
    if (timeout_ms == 0U || timeout_ms > BB_MPU6050_MAX_I2C_TIMEOUT_MS) {
        return ESP_ERR_INVALID_ARG;
    }
    s_io_timeout_ms = timeout_ms;
    return ESP_OK;
}
