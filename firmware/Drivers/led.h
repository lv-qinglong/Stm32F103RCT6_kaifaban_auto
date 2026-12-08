#ifndef LED_H
#define LED_H

#include <stdint.h>

typedef enum {
    LED_ID_0 = 0,
    LED_ID_1 = 1
} LedId;

typedef enum {
    LED_MODE_OFF = 0,
    LED_MODE_ON,
    LED_MODE_BLINK_SLOW,   /* ~1 Hz  heartbeat */
    LED_MODE_BLINK_FAST,   /* ~4 Hz  alarm */
    LED_MODE_BLINK_ONCE
} LedMode;

void LED_Init(void);
void LED_Set(LedId id, int on);
void LED_SetMode(LedId id, LedMode mode);
void LED_Task(uint32_t now_ms);

#endif
