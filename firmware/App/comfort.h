#ifndef COMFORT_H
#define COMFORT_H

#include <stdint.h>
#include "storage.h"
#include "dht11.h"

typedef enum {
    COMFORT_OK = 0,
    COMFORT_COLD,
    COMFORT_HOT,
    COMFORT_DRY,
    COMFORT_HUMID,
    COMFORT_COLD_DRY,
    COMFORT_HOT_HUMID,
    COMFORT_SENSOR_FAIL
} ComfortLevel;

typedef struct {
    ComfortLevel level;
    int score;              /* 0-100 */
    const char *title;      /* short Chinese title */
    const char *advice;     /* one-line advice */
    uint8_t alarm;          /* 1 if outside user thresholds */
} ComfortResult;

void Comfort_Evaluate(const Dht11Data *dht, const AppConfig *cfg, ComfortResult *out);
void Comfort_UpdateStats(DailyStats *st, const Dht11Data *dht, uint16_t year, uint8_t month, uint8_t day);

#endif
