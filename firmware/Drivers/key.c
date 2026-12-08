#include "key.h"
#include "board_config.h"
#include "gpio_util.h"

typedef struct {
    GPIO_TypeDef *port;
    uint32_t pin;
    uint8_t active_high;
    uint8_t stable;
    uint8_t raw_last;
    uint32_t last_change;
    uint32_t press_tick;
    uint8_t long_fired;
    KeyEvent pending;
} KeyCtx;

static KeyCtx s_keys[KEY_ID_COUNT];

static int key_raw(const KeyCtx *k)
{
    int level = GPIO_ReadPin(k->port, k->pin);
    if (k->active_high) {
        return level;
    }
    return !level;
}

void Key_Init(void)
{
    s_keys[KEY_ID_WKUP].port = KEY_WKUP_PORT;
    s_keys[KEY_ID_WKUP].pin = KEY_WKUP_PIN;
    s_keys[KEY_ID_WKUP].active_high = KEY_WKUP_ACTIVE_HIGH;

    s_keys[KEY_ID_0].port = KEY0_PORT;
    s_keys[KEY_ID_0].pin = KEY0_PIN;
    s_keys[KEY_ID_0].active_high = KEY0_ACTIVE_HIGH;

    s_keys[KEY_ID_1].port = KEY1_PORT;
    s_keys[KEY_ID_1].pin = KEY1_PIN;
    s_keys[KEY_ID_1].active_high = KEY1_ACTIVE_HIGH;

    for (int i = 0; i < KEY_ID_COUNT; i++) {
        KeyCtx *k = &s_keys[i];
        /* Input with pull-up/down via ODR */
        GPIO_ConfigPin(k->port, k->pin, GPIO_MODE_IN_PU_PD);
        if (k->active_high) {
            GPIO_WritePin(k->port, k->pin, 0); /* pull-down */
        } else {
            GPIO_WritePin(k->port, k->pin, 1); /* pull-up */
        }
        k->stable = 0;
        k->raw_last = 0;
        k->last_change = 0;
        k->press_tick = 0;
        k->long_fired = 0;
        k->pending = KEY_EVT_NONE;
    }
}

void Key_Task(uint32_t now_ms)
{
    for (int i = 0; i < KEY_ID_COUNT; i++) {
        KeyCtx *k = &s_keys[i];
        int raw = key_raw(k);

        if ((uint8_t)raw != k->raw_last) {
            k->raw_last = (uint8_t)raw;
            k->last_change = now_ms;
        }

        if ((now_ms - k->last_change) < KEY_DEBOUNCE_MS) {
            continue;
        }

        if (raw && !k->stable) {
            /* press edge */
            k->stable = 1;
            k->press_tick = now_ms;
            k->long_fired = 0;
        } else if (!raw && k->stable) {
            /* release edge */
            k->stable = 0;
            if (!k->long_fired) {
                k->pending = KEY_EVT_SHORT;
            }
        } else if (raw && k->stable) {
            if (!k->long_fired && (now_ms - k->press_tick) >= KEY_LONG_MS) {
                k->long_fired = 1;
                k->pending = KEY_EVT_LONG;
                k->press_tick = now_ms; /* for repeat base */
            } else if (k->long_fired && (now_ms - k->press_tick) >= KEY_REPEAT_MS) {
                k->press_tick = now_ms;
                k->pending = KEY_EVT_REPEAT;
            }
        }
    }
}

KeyEvent Key_PopEvent(KeyId id)
{
    if (id >= KEY_ID_COUNT) {
        return KEY_EVT_NONE;
    }
    KeyEvent e = s_keys[id].pending;
    s_keys[id].pending = KEY_EVT_NONE;
    return e;
}

int Key_IsPressed(KeyId id)
{
    if (id >= KEY_ID_COUNT) {
        return 0;
    }
    return s_keys[id].stable;
}
