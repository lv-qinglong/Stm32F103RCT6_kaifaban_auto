#ifndef UI_H
#define UI_H

#include <stdint.h>
#include "storage.h"
#include "dht11.h"
#include "comfort.h"
#include "rtc_time.h"

void UI_Init(void);
void UI_OnKey(uint8_t key_id, uint8_t event);
void UI_Tick(uint32_t now_ms);
void UI_NotifySensor(const Dht11Data *dht, const ComfortResult *cr);
void UI_WakeScreen(uint32_t now_ms);
int UI_IsScreenOn(void);
AppConfig *UI_GetConfig(void);
DailyStats *UI_GetStats(void);

#endif
