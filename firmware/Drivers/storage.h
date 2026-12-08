#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>

typedef struct {
    uint32_t magic;
    int8_t temp_low;
    int8_t temp_high;
    uint8_t humi_low;
    uint8_t humi_high;
    uint8_t screen_timeout_sec; /* 0 = never */
    uint8_t night_contrast;     /* 0-255, used after 22:00 */
    uint8_t alarm_enable;
    uint8_t reserved0;
    uint16_t mute_minutes;
    uint16_t crc;
} AppConfig;

typedef struct {
    uint32_t magic;
    uint8_t day;     /* day-of-month marker for daily stats */
    uint8_t month;
    uint16_t year;
    int16_t t_min_x10;
    int16_t t_max_x10;
    int16_t t_sum_x10;
    uint16_t t_count;
    uint8_t h_min;
    uint8_t h_max;
    uint16_t h_sum;
    uint16_t h_count;
    uint16_t crc;
} DailyStats;

void Storage_Init(void);
void Storage_LoadConfig(AppConfig *cfg);
int Storage_SaveConfig(const AppConfig *cfg);
void Storage_LoadStats(DailyStats *st);
int Storage_SaveStats(const DailyStats *st);
void Storage_DefaultConfig(AppConfig *cfg);
void Storage_ResetStats(DailyStats *st, uint16_t year, uint8_t month, uint8_t day);

#endif
