#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_common.h"

/*
 * =========================================================================
 * SPI Sensor Backend Selection (Single Active Backend)
 * =========================================================================
 */
#define BB_SPI_BACKEND_ADXL345  1
#define BB_SPI_BACKEND_BMI160   2

#ifndef BB_SPI_SENSOR_BACKEND
#define BB_SPI_SENSOR_BACKEND   BB_SPI_BACKEND_BMI160
#endif

/*
 * =========================================================================
 * Hardware Profile Selection
 * =========================================================================
 * - Default (no macro): Safe unconfigured profile (all GPIOs GPIO_NUM_NC,
 *   LED disabled, OLED disabled).
 * - BB_PROFILE_TRIALDY_PROPOSED / BB_BUILD_TEST_ENABLE_ALL:
 *   Contributor-proposed ESP32-S3-DevKitC-1 mapping (COMPILE/LINK TEST ONLY
 *   in canonical monorepo — DO NOT FLASH without hardware bring-up).
 *
 * Hardware Distinction (MicroSD):
 * - Contributor's latest hardware report identifies a `v474` microSD module
 *   with an onboard AMS1117-3.3 regulator requiring VCC -> 5V (3.3V SPI logic).
 * - Do NOT assume a previously referenced `HW-203` module has identical
 *   supply voltage requirements.
 *
 * Forbidden ESP32-S3 pins:
 *   0, 3, 45, 46 : boot/strapping
 *   19, 20       : native USB-JTAG/Serial
 *   22..25       : unavailable on standard ESP32-S3 packages
 *   26..32       : internal SPI Flash
 *   33..37       : internal Octal PSRAM (if N16R8 / Octal variant)
 *   38, 48       : onboard WS2812 RGB LED (DevKitC-1 v1.1 / v1.0)
 *   39..42       : JTAG
 *   43, 44       : UART0 TX/RX (USB-UART monitor/flash)
 */

#if defined(BB_PROFILE_TRIALDY_PROPOSED) || defined(BB_BUILD_TEST_ENABLE_ALL)
/* COMPILE/LINK TEST ONLY — Contributor-proposed mapping (DO NOT FLASH) */
#define BB_SD_SPI_HOST          SPI2_HOST
#define BB_SD_PIN_MOSI          GPIO_NUM_11  /* SD_MOSI */
#define BB_SD_PIN_MISO          GPIO_NUM_13  /* SD_MISO */
#define BB_SD_PIN_SCLK          GPIO_NUM_12  /* SD_SCK  */
#define BB_SD_PIN_CS            GPIO_NUM_10  /* SD_CS   */
#define BB_SD_MAX_FREQ_KHZ      4000         /* 4 MHz max breadboard-safe */
#define BB_SD_MAX_OPEN_FILES    4

#define BB_BMI160_SPI_HOST      SPI3_HOST
#define BB_BMI160_PIN_MOSI      GPIO_NUM_5   /* BMI_MOSI */
#define BB_BMI160_PIN_MISO      GPIO_NUM_7   /* BMI_MISO */
#define BB_BMI160_PIN_SCLK      GPIO_NUM_6   /* BMI_SCK  */
#define BB_BMI160_PIN_CS        GPIO_NUM_4   /* BMI_CS   */
#define BB_BMI160_CLK_HZ        2000000

#define BB_ADXL_SPI_HOST        SPI3_HOST
#define BB_ADXL_PIN_MOSI        GPIO_NUM_5   /* Legacy fallback */
#define BB_ADXL_PIN_MISO        GPIO_NUM_7   /* Legacy fallback */
#define BB_ADXL_PIN_SCLK        GPIO_NUM_6   /* Legacy fallback */
#define BB_ADXL_PIN_CS          GPIO_NUM_4   /* Legacy fallback */
#define BB_ADXL_CLK_HZ          2000000

#define BB_MPU_I2C_PORT         I2C_NUM_0
#define BB_MPU_PIN_SDA          GPIO_NUM_17  /* MPU_SDA */
#define BB_MPU_PIN_SCL          GPIO_NUM_18  /* MPU_SCL */
#define BB_MPU_I2C_ADDR         0x68
#define BB_MPU_SCL_HZ           100000

/* External Status LED disabled (no external LED in final BOM). */
#define BB_LED_PIN              GPIO_NUM_NC

#ifndef BB_ENABLE_OLED
#define BB_ENABLE_OLED          1            /* COMPILE/LINK TEST ONLY */
#endif
#define BB_OLED_I2C_PORT        I2C_NUM_1
#define BB_OLED_PIN_SDA         GPIO_NUM_1   /* OLED_SDA */
#define BB_OLED_PIN_SCL         GPIO_NUM_2   /* OLED_SCL */
#define BB_OLED_I2C_ADDR        0x3C
#define BB_OLED_WIDTH           128U
#define BB_OLED_HEIGHT          32           /* 0.91-inch 128x32 */
#else
/* Default Safe Configuration (ALL PINS GPIO_NUM_NC / UNVERIFIED ON HARDWARE) */
#define BB_SD_SPI_HOST          SPI2_HOST
#define BB_SD_PIN_MOSI          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_MISO          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_SCLK          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_CS            GPIO_NUM_NC  /* TBD */
#define BB_SD_MAX_FREQ_KHZ      4000         /* 4 MHz max breadboard-safe */
#define BB_SD_MAX_OPEN_FILES    4

#define BB_BMI160_SPI_HOST      SPI3_HOST
#define BB_BMI160_PIN_MOSI      GPIO_NUM_NC  /* TBD */
#define BB_BMI160_PIN_MISO      GPIO_NUM_NC  /* TBD */
#define BB_BMI160_PIN_SCLK      GPIO_NUM_NC  /* TBD */
#define BB_BMI160_PIN_CS        GPIO_NUM_NC  /* TBD */
#define BB_BMI160_CLK_HZ        2000000

#define BB_ADXL_SPI_HOST        SPI3_HOST
#define BB_ADXL_PIN_MOSI        GPIO_NUM_NC  /* TBD */
#define BB_ADXL_PIN_MISO        GPIO_NUM_NC  /* TBD */
#define BB_ADXL_PIN_SCLK        GPIO_NUM_NC  /* TBD */
#define BB_ADXL_PIN_CS          GPIO_NUM_NC  /* TBD */
#define BB_ADXL_CLK_HZ          2000000

#define BB_MPU_I2C_PORT         I2C_NUM_0
#define BB_MPU_PIN_SDA          GPIO_NUM_NC  /* TBD */
#define BB_MPU_PIN_SCL          GPIO_NUM_NC  /* TBD */
#define BB_MPU_I2C_ADDR         0x68
#define BB_MPU_SCL_HZ           100000

#define BB_LED_PIN              GPIO_NUM_NC  /* External LED disabled */

#define BB_ENABLE_OLED          0
#define BB_OLED_I2C_PORT        I2C_NUM_1
#define BB_OLED_PIN_SDA         GPIO_NUM_NC  /* TBD */
#define BB_OLED_PIN_SCL         GPIO_NUM_NC  /* TBD */
#define BB_OLED_I2C_ADDR        0x3C
#define BB_OLED_WIDTH           128U
#define BB_OLED_HEIGHT          32
#endif /* BB_PROFILE_TRIALDY_PROPOSED || BB_BUILD_TEST_ENABLE_ALL */

/* =========================================================================
 * Capture Policy & Static Memory Budgets (2s pre + 2s post MVP default)
 * ========================================================================= */
#define BB_SAMPLE_RATE_HZ       100U
#define BB_CAPTURE_PERIOD_MS    10U          /* 100 Hz */
#define BB_PRE_COUNT            400U         /* ~2.0 s across 2 sensors (200 rec/s) */
#define BB_POST_COUNT           400U         /* ~2.0 s across 2 sensors (200 rec/s) */
#define BB_EVENT_CAPACITY       (BB_PRE_COUNT + 1U + BB_POST_COUNT)

#define BB_TRIG_HIGH_MG         2000         /* 2.0 g magnitude threshold */
#define BB_TRIG_LOW_MG          1200         /* 1.2 g hysteresis rearm */
#define BB_TRIG_STREAK          3U           /* 3 consecutive samples */
#define BB_MAX_POST_US          3000000ULL   /* 3.0 s post-capture safety deadline */

/* =========================================================================
 * FreeRTOS Dual-Core 5-Owner Task & Time-Scheduling Boundaries
 * ========================================================================= */
#define BB_SAMPLE_QUEUE_DEPTH     32U        /* MPSC queue: mpu_acq + bmi_acq -> core_fsm */
#define BB_WRITE_REQ_QUEUE_DEPTH  1U         /* Core 1 -> Core 0 frozen job handoff */
#define BB_WRITE_DONE_QUEUE_DEPTH 1U         /* Core 0 -> Core 1 completion token reply */

#define BB_CORE_TASK_CORE       1
#define BB_CORE_TASK_PRIO       10
#define BB_CORE_TASK_STACK      4096
#define BB_CORE_TICK_WAIT_MS    10U          /* Max wait on q_samples before bb_tick() */

#define BB_BMI_TASK_CORE        1
#define BB_BMI_TASK_PRIO        9
#define BB_BMI_TASK_STACK       3072
#define BB_BMI_PERIOD_MS        10U          /* 100 Hz via xTaskDelayUntil() */
#define BB_BMI_PHASE_OFFSET_MS  5U           /* Nominal +5 ms stagger from MPU6050 */
#define BB_BMI_IO_TIMEOUT_MS    2U           /* Bounded SPI transaction budget */

#define BB_MPU_TASK_CORE        1
#define BB_MPU_TASK_PRIO        8
#define BB_MPU_TASK_STACK       3072
#define BB_MPU_PERIOD_MS        10U          /* 100 Hz via xTaskDelayUntil() */
#define BB_MPU_PHASE_OFFSET_MS  0U           /* Nominal 0 ms phase */
#define BB_MPU_IO_TIMEOUT_MS    10U          /* Bounded I2C transaction timeout */

#define BB_WRITER_TASK_CORE     0
#define BB_WRITER_TASK_PRIO     6
#define BB_WRITER_TASK_STACK    8192

#define BB_HTTPD_TASK_CORE      0
#define BB_HTTPD_TASK_PRIO      5
#define BB_HTTPD_TASK_STACK     8192

#define BB_UI_TASK_CORE         0
#define BB_UI_TASK_PRIO         2
#define BB_UI_TASK_STACK        4096
#define BB_UI_PERIOD_MS         500U         /* 2 Hz OLED refresh via xTaskDelayUntil() */

/* Legacy aliases kept for current main.c until 5-task split completes */
#define BB_CAPTURE_TASK_CORE    BB_CORE_TASK_CORE
#define BB_CAPTURE_TASK_PRIO    BB_CORE_TASK_PRIO
#define BB_CAPTURE_TASK_STACK   BB_CORE_TASK_STACK

#endif /* BOARD_CONFIG_H */
