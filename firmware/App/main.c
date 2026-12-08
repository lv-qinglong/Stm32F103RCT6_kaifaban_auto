#include "board_config.h"
#include "gpio_util.h"
#include "delay.h"
#include "led.h"
#include "key.h"
#include "oled.h"
#include "dht11.h"
#include "usart.h"
#include "rtc_time.h"
#include "storage.h"
#include "comfort.h"
#include "ui.h"

extern uint32_t SystemCoreClock;

static void boot_splash(void)
{
    OLED_Clear();
    OLED_DrawUtf8Centered(8, "舒适屋", 0);
    OLED_DrawUtf8Centered(28, "居家温湿度管家", 0);
    OLED_DrawText8x16(40, 48, APP_VERSION_STR, 0);
    OLED_Refresh();
    LED_Set(LED_ID_0, 1);
    LED_Set(LED_ID_1, 1);
    Delay_ms(900);
    LED_Set(LED_ID_0, 0);
    LED_Set(LED_ID_1, 0);
    Delay_ms(200);
}

int main(void)
{
    GPIO_EnableClocks();
    Delay_Init();
    LED_Init();
    /* Bring OLED up first so a hang later still leaves a splash on screen */
    OLED_Init();
    LED_Set(LED_ID_0, 1);
    boot_splash();

    Key_Init();
    USART_Init();
    Storage_Init();
    RTC_Time_Init();
    DHT11_Init();

    USART_Printf("\nComfortNest %s\n", APP_VERSION_STR);
    USART_Printf("Clock=%lu Hz OLED=I2C PB6/PB7 addr=0x%02X\n",
                 (unsigned long)SystemCoreClock, (unsigned)OLED_I2C_ADDR);

    UI_Init();
    UI_WakeScreen(millis());

    /* First sensor read after DHT11 power-up settle */
    Delay_ms(1000);

    uint32_t last_sensor = 0;
    uint32_t last_ui = 0;

    Dht11Data dht;
    ComfortResult cr;
    DHT11_Read(&dht);
    Comfort_Evaluate(&dht, UI_GetConfig(), &cr);
    UI_NotifySensor(&dht, &cr);

    while (1) {
        uint32_t now = millis();

        Key_Task(now);
        for (int i = 0; i < KEY_ID_COUNT; i++) {
            KeyEvent e = Key_PopEvent((KeyId)i);
            if (e != KEY_EVT_NONE) {
                UI_OnKey((uint8_t)i, (uint8_t)e);
                USART_Printf("KEY%d evt=%u\n", i, (unsigned)e);
            }
        }

        if ((now - last_sensor) >= SENSOR_PERIOD_MS) {
            last_sensor = now;
            if (DHT11_Read(&dht) == 0) {
                Comfort_Evaluate(&dht, UI_GetConfig(), &cr);
                UI_NotifySensor(&dht, &cr);
                USART_Printf("T=%d.%d H=%u score=%d alarm=%u\n",
                             dht.temp_x10 / 10, dht.temp_x10 % 10,
                             dht.humi, cr.score, cr.alarm);
            } else {
                Comfort_Evaluate(&dht, UI_GetConfig(), &cr);
                UI_NotifySensor(&dht, &cr);
                USART_Printf("DHT11 fail total=%u\n", dht.fail_count);
            }
        }

        if ((now - last_ui) >= UI_PERIOD_MS) {
            last_ui = now;
            UI_Tick(now);
            LED_Task(now);
        }
    }
}
