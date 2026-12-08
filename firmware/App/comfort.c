#include "comfort.h"
#include "board_config.h"

void Comfort_Evaluate(const Dht11Data *dht, const AppConfig *cfg, ComfortResult *out)
{
    out->score = 0;
    out->alarm = 0;
    out->level = COMFORT_SENSOR_FAIL;
    out->title = "采样失败";
    out->advice = "请检查传感器接线";

    if (!dht || !dht->valid) {
        return;
    }

    int t = dht->temp_x10 / 10;
    int h = dht->humi;
    int score = 100;

    /* Temperature scoring around ideal band */
    if (t < IDEAL_TEMP_LOW_C) {
        score -= (IDEAL_TEMP_LOW_C - t) * 6;
    } else if (t > IDEAL_TEMP_HIGH_C) {
        score -= (t - IDEAL_TEMP_HIGH_C) * 6;
    }

    if (h < IDEAL_HUMI_LOW_PCT) {
        score -= (IDEAL_HUMI_LOW_PCT - h) * 2;
    } else if (h > IDEAL_HUMI_HIGH_PCT) {
        score -= (h - IDEAL_HUMI_HIGH_PCT) * 2;
    }

    if (score < 0) score = 0;
    if (score > 100) score = 100;
    out->score = score;

    int cold = (t < IDEAL_TEMP_LOW_C);
    int hot = (t > IDEAL_TEMP_HIGH_C);
    int dry = (h < IDEAL_HUMI_LOW_PCT);
    int humid = (h > IDEAL_HUMI_HIGH_PCT);

    if (!cold && !hot && !dry && !humid) {
        out->level = COMFORT_OK;
        out->title = "适宜";
        out->advice = "环境舒适，保持通风";
    } else if (cold && dry) {
        out->level = COMFORT_COLD_DRY;
        out->title = "偏冷偏干";
        out->advice = "添衣并开启加湿";
    } else if (hot && humid) {
        out->level = COMFORT_HOT_HUMID;
        out->title = "偏热偏湿";
        out->advice = "开窗通风或除湿";
    } else if (cold) {
        out->level = COMFORT_COLD;
        out->title = "偏冷";
        out->advice = "注意添衣保暖";
    } else if (hot) {
        out->level = COMFORT_HOT;
        out->title = "偏热";
        out->advice = "通风降温更舒适";
    } else if (dry) {
        out->level = COMFORT_DRY;
        out->title = "偏干";
        out->advice = "建议加湿护肤";
    } else {
        out->level = COMFORT_HUMID;
        out->title = "偏湿";
        out->advice = "注意防霉除湿";
    }

    /* Night sleep tip refinement */
    if (out->level == COMFORT_OK && (h >= 45 && h <= 55) && (t >= 20 && t <= 24)) {
        out->advice = "很适合睡眠休息";
    }

    if (cfg) {
        if (t < cfg->temp_low || t > cfg->temp_high ||
            h < cfg->humi_low || h > cfg->humi_high) {
            out->alarm = 1;
        }
    }
}

void Comfort_UpdateStats(DailyStats *st, const Dht11Data *dht, uint16_t year, uint8_t month, uint8_t day)
{
    if (!st || !dht || !dht->valid) {
        return;
    }
    if (st->day != day || st->month != month || st->year != year) {
        Storage_ResetStats(st, year, month, day);
    }

    int16_t t = dht->temp_x10;
    uint8_t h = dht->humi;

    if (t < st->t_min_x10) st->t_min_x10 = t;
    if (t > st->t_max_x10) st->t_max_x10 = t;
    st->t_sum_x10 = (int16_t)(st->t_sum_x10 + t);
    st->t_count++;

    if (h < st->h_min) st->h_min = h;
    if (h > st->h_max) st->h_max = h;
    st->h_sum = (uint16_t)(st->h_sum + h);
    st->h_count++;
}
