#include "board_config.h"
#include "gpio_util.h"
#include "delay.h"
#include "led.h"
#include "usart.h"
#include "oled.h"

/*
 * Minimal OLED recovery / bring-up test.
 *
 * Wiring (must match):
 *   OLED1 GND  -> GND
 *   OLED2 VCC  -> 3.3V
 *   OLED3 SCL  -> PB8
 *   OLED4 SDI  -> PB9
 *   OLED5 RES  -> PB14   <<<< IMPORTANT: connect RESET here
 *   OLED6 A0   -> PB12
 *   OLED7 CS   -> PB13
 *
 * Expected:
 *   - LED0/LED1 blink every 500ms (proves MCU runs)
 *   - Screen: full white -> full black -> checker -> "OLED OK"
 *   - USART1 115200 prints steps
 */

extern uint32_t SystemCoreClock;

static void fill_pattern(int mode)
{
    OLED_Clear();
    if (mode == 0) {
        OLED_FillRect(0, 0, 128, 64, 1); /* white */
    } else if (mode == 1) {
        /* already black */
    } else if (mode == 2) {
        for (int y = 0; y < 64; y++) {
            for (int x = 0; x < 128; x++) {
                if (((x / 8) + (y / 8)) & 1) {
                    OLED_SetPixel(x, y, 1);
                }
            }
        }
    } else {
        OLED_DrawUtf8Centered(8, "舒适屋", 0);
        OLED_DrawText8x16(32, 32, "OLED OK", 0);
        OLED_DrawText8x16(24, 48, "PB8-9-12-13", 0);
    }
    OLED_Refresh();
}

int main(void)
{
    GPIO_EnableClocks();
    Delay_Init();
    LED_Init();
    USART_Init();

    USART_Printf("\n[OLED_TEST] start clk=%lu\n", (unsigned long)SystemCoreClock);
    USART_Printf("[OLED_TEST] Connect RES->PB14 then power cycle if blank\n");

    /* Prove MCU alive immediately */
    LED_Set(LED_ID_0, 1);
    LED_Set(LED_ID_1, 1);
    Delay_ms(200);
    LED_Set(LED_ID_0, 0);
    LED_Set(LED_ID_1, 0);

    OLED_Init();
    USART_Printf("[OLED_TEST] OLED_Init done\n");

    uint32_t mode = 0;
    uint32_t last = 0;
    while (1) {
        uint32_t now = millis();
        if ((now - last) >= 800U) {
            last = now;
            fill_pattern((int)(mode % 4U));
            USART_Printf("[OLED_TEST] pattern %lu\n", (unsigned long)(mode % 4U));
            mode++;
            LED_Set(LED_ID_0, (int)(mode & 1U));
            LED_Set(LED_ID_1, (int)!(mode & 1U));
        }
    }
}
