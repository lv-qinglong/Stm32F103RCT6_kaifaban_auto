#ifndef RTC_TIME_H
#define RTC_TIME_H

#include <stdint.h>

typedef struct {
    uint16_t year; /* 2000+ */
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint8_t wday; /* 0=Sun ... 6=Sat */
} RtcDateTime;

void RTC_Time_Init(void);
void RTC_Time_Get(RtcDateTime *dt);
void RTC_Time_Set(const RtcDateTime *dt);
uint32_t RTC_Time_GetCounter(void);
int RTC_Time_IsValid(void);

#endif
