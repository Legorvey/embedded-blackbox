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
 *   Contributor-supplied EasyEDA net-label mapping (UNVERIFIED ON HARDWARE,
 *   COMPILE/LINK TEST ONLY — DO NOT FLASH).
 *
 * Forbidden ESP32-S3 pins:
 *   0, 3, 45, 46 : boot/strapping
 *   19, 20       : native USB-JTAG/Serial
 *   22..25       : unavailable on standard ESP32-S3 packages
 *   26..32       : internal SPI Flash
 *   33..37       : internal Octal PSRAM (if N16R8 / Octal variant)
 */

#if defined(BB_PROFILE_TRIALDY_PROPOSED) || defined(BB_BUILD_TEST_ENABLE_ALL)
/* COMPILE/LINK TEST ONLY — Contributor-supplied Trialdy EasyEDA mapping (DO NOT FLASH) */
#define BB_SD_SPI_HOST          SPI2_HOST
#define BB_SD_PIN_MOSI          GPIO_NUM_11  /* SD_MOSI */
#define BB_SD_PIN_MISO          GPIO_NUM_13  /* SD_MISO */
#define BB_SD_PIN_SCLK          GPIO_NUM_12  /* SD_SCK  */
#define BB_SD_PIN_CS            GPIO_NUM_10  /* SD_CS   */
#define BB_SD_MAX_FREQ_KHZ      10000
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
#define BB_MPU_SCL_HZ           400000

/* GPIO2 is allocated to OLED_SCL; external LED is disabled. */
#define BB_LED_PIN              GPIO_NUM_NC

#define BB_ENABLE_OLED          1            /* COMPILE/LINK TEST ONLY */
#define BB_OLED_I2C_PORT        I2C_NUM_1
#define BB_OLED_PIN_SDA         GPIO_NUM_1   /* OLED_SDA */
#define BB_OLED_PIN_SCL         GPIO_NUM_2   /* OLED_SCL */
#define BB_OLED_I2C_ADDR        0x3C         /* Unconfirmed: requires physical I2C scan */
#define BB_OLED_HEIGHT          32           /* 0.91-inch 128x32 */
#else
/* Default Safe Configuration (ALL PINS GPIO_NUM_NC / UNVERIFIED ON HARDWARE) */
#define BB_SD_SPI_HOST          SPI2_HOST
#define BB_SD_PIN_MOSI          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_MISO          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_SCLK          GPIO_NUM_NC  /* TBD */
#define BB_SD_PIN_CS            GPIO_NUM_NC  /* TBD */
#define BB_SD_MAX_FREQ_KHZ      10000        /* Conservative 10 MHz for breadboard */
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
#define BB_MPU_SCL_HZ           400000

#define BB_LED_PIN              GPIO_NUM_NC  /* Disabled (GPIO2 -> OLED_SCL) */

#define BB_ENABLE_OLED          0
#define BB_OLED_I2C_PORT        I2C_NUM_1
#define BB_OLED_PIN_SDA         GPIO_NUM_NC  /* TBD */
#define BB_OLED_PIN_SCL         GPIO_NUM_NC  /* TBD */
#define BB_OLED_I2C_ADDR        0x3C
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
 * FreeRTOS Dual-Core Task Budgets
 * ========================================================================= */
#define BB_CAPTURE_TASK_CORE    1
#define BB_CAPTURE_TASK_PRIO    10
#define BB_CAPTURE_TASK_STACK   4096

#define BB_WRITER_TASK_CORE     0
#define BB_WRITER_TASK_PRIO     6
#define BB_WRITER_TASK_STACK    8192

#endif /* BOARD_CONFIG_H */
