#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/*
 * ComfortNest board pin map
 * Target: STM32F103RCT6 Mini V2.0 / mcudev-style core board
 *
 * Onboard:
 *   LED0  PA8  active-low
 *   LED1  PD2  active-low
 *   WK_UP PA0  active-high (external pull-down, press -> 3V3)
 *   KEY0  PC1  active-low  (external pull-up, press -> GND)
 *   KEY1  PC13 active-low  (external pull-up, press -> GND)
 *   0.96" OLED (SSD1306, 4-pin I2C):
 *     SCL=PB6, SDA=PB7, addr 0x3C (0x78). VCC=3.3V
 *   USART1 PA9(TX)/PA10(RX) via CH340 @ 115200
 *   LSE 32.768 kHz for RTC
 *
 * External:
 *   DHT11 DATA -> PA1 (3.3V / GND). Change DHT11_PIN if your wiring differs.
 */

#include "stm32f103xb.h"

extern uint32_t SystemCoreClock;

#define SYSTEM_CLOCK_HZ         72000000UL

#define LED0_PORT               GPIOA
#define LED0_PIN                8U
#define LED1_PORT               GPIOD
#define LED1_PIN                2U

#define KEY_WKUP_PORT           GPIOA
#define KEY_WKUP_PIN            0U
#define KEY_WKUP_ACTIVE_HIGH    1

#define KEY0_PORT               GPIOC
#define KEY0_PIN                1U
#define KEY0_ACTIVE_HIGH        0

#define KEY1_PORT               GPIOC
#define KEY1_PIN                13U
#define KEY1_ACTIVE_HIGH        0

/* 0.96" SSD1306 I2C OLED */
#define OLED_I2C_SCL_PORT       GPIOB
#define OLED_I2C_SCL_PIN        6U
#define OLED_I2C_SDA_PORT       GPIOB
#define OLED_I2C_SDA_PIN        7U
#define OLED_I2C_ADDR           0x78U /* 0x3C<<1; alternate modules use 0x7A */

#define DHT11_PORT              GPIOA
#define DHT11_PIN               1U

#define USART_DEBUG             USART1
#define USART_BAUD              115200U

/* Comfort defaults (home living room, China climate guidance) */
#define DEFAULT_TEMP_LOW_C      16
#define DEFAULT_TEMP_HIGH_C     28
#define DEFAULT_HUMI_LOW_PCT    35
#define DEFAULT_HUMI_HIGH_PCT   70
#define IDEAL_TEMP_LOW_C        18
#define IDEAL_TEMP_HIGH_C       26
#define IDEAL_HUMI_LOW_PCT      40
#define IDEAL_HUMI_HIGH_PCT     60

#define SENSOR_PERIOD_MS        2000U
#define UI_PERIOD_MS            100U
#define KEY_DEBOUNCE_MS         30U
#define KEY_LONG_MS             800U
#define KEY_REPEAT_MS           180U
#define SCREEN_TIMEOUT_SEC_DEF  60U
#define ALARM_MUTE_MIN_DEF      30U

#define CONFIG_FLASH_ADDR       0x0803F800UL
#define CONFIG_MAGIC            0x434E5354UL /* 'CNST' */
#define APP_VERSION_STR         "v1.1.0"

#endif
