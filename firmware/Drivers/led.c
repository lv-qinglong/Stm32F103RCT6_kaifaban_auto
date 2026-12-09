#include "led.h"
#include "board_config.h"
#include "gpio_util.h"

typedef struct {
    GPIO_TypeDef *port;
    uint32_t pin;
    LedMode mode;
    uint32_t last_toggle;
    uint8_t state;
    uint8_t once_pending;
} LedCtx;

static LedCtx s_leds[2];

static void led_apply(LedCtx *led, int on)
{
    /* Active-low LEDs */
    GPIO_WritePin(led->port, led->pin, on ? 0 : 1);
    led->state = on ? 1 : 0;
}

void LED_Init(void)
{
    s_leds[0].port = LED0_PORT;
    s_leds[0].pin = LED0_PIN;
    s_leds[1].port = LED1_PORT;
    s_leds[1].pin = LED1_PIN;

    for (int i = 0; i < 2; i++) {
        GPIO_ConfigPin(s_leds[i].port, s_leds[i].pin, GPIO_MODE_OUT_PP_10MHZ);
        led_apply(&s_leds[i], 0);
        s_leds[i].mode = LED_MODE_OFF;
        s_leds[i].last_toggle = 0;
        s_leds[i].once_pending = 0;
    }
}

void LED_Set(LedId id, int on)
{
    if (id > LED_ID_1) {
        return;
    }
    s_leds[id].mode = on ? LED_MODE_ON : LED_MODE_OFF;
    led_apply(&s_leds[id], on);
}

void LED_SetMode(LedId id, LedMode mode)
{
    if (id > LED_ID_1) {
        return;
    }
    s_leds[id].mode = mode;
    if (mode == LED_MODE_OFF) {
        led_apply(&s_leds[id], 0);
    } else if (mode == LED_MODE_ON) {
        led_apply(&s_leds[id], 1);
    } else if (mode == LED_MODE_BLINK_ONCE) {
        led_apply(&s_leds[id], 1);
        s_leds[id].once_pending = 1;
        s_leds[id].last_toggle = 0; /* filled on next task with now */
    }
}

void LED_Task(uint32_t now_ms)
{
    for (int i = 0; i < 2; i++) {
        LedCtx *led = &s_leds[i];
        uint32_t period = 0;
        if (led->mode == LED_MODE_BLINK_SLOW) {
            period = 500;
        } else if (led->mode == LED_MODE_BLINK_FAST) {
            period = 125;
        } else if (led->mode == LED_MODE_BLINK_ONCE) {
            if (led->last_toggle == 0) {
                led->last_toggle = now_ms;
            }
            if ((now_ms - led->last_toggle) >= 80U) {
                led_apply(led, 0);
                led->mode = LED_MODE_OFF;
                led->once_pending = 0;
            }
            continue;
        } else {
            continue;
        }

        if ((now_ms - led->last_toggle) >= period) {
            led->last_toggle = now_ms;
            led_apply(led, !led->state);
        }
    }
}
