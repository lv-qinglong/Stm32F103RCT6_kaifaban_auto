#include "ui.h"
#include "oled.h"
#include "key.h"
#include "led.h"
#include "storage.h"
#include "usart.h"
#include "delay.h"
#include "board_config.h"
#include <stdio.h>

typedef enum {
    PAGE_HOME = 0,
    PAGE_ADVICE,
    PAGE_TODAY,
    PAGE_ALARM,
    PAGE_CLOCK,
    PAGE_SYSTEM,
    PAGE_COUNT
} PageId;

typedef enum {
    EDIT_NONE = 0,
    EDIT_ALARM_ITEM,
    EDIT_CLOCK_ITEM,
    EDIT_SYS_ITEM
} EditMode;

static AppConfig s_cfg;
static DailyStats s_stats;
static Dht11Data s_dht;
static ComfortResult s_cr;
static RtcDateTime s_dt;

static PageId s_page = PAGE_HOME;
static EditMode s_edit = EDIT_NONE;
static int s_cursor = 0;
static int s_dirty_cfg = 0;
static int s_dirty_stats = 0;
static int s_screen_on = 1;
static uint32_t s_last_input_ms = 0;
static uint32_t s_mute_until_ms = 0;
static uint32_t s_last_draw_ms = 0;
static uint32_t s_last_stats_save_ms = 0;
static uint8_t s_blink = 0;
static char s_toast[24];
static uint32_t s_toast_until = 0;
static int s_need_refresh = 1;

static const char *page_title(PageId p)
{
    switch (p) {
    case PAGE_HOME: return "舒适屋";
    case PAGE_ADVICE: return "生活建议";
    case PAGE_TODAY: return "今日统计";
    case PAGE_ALARM: return "报警阈值";
    case PAGE_CLOCK: return "时钟设置";
    case PAGE_SYSTEM: return "系统设置";
    default: return "";
    }
}

static void toast(const char *msg, uint32_t now, uint32_t ms)
{
    unsigned i = 0;
    while (msg[i] && i < sizeof(s_toast) - 1) {
        s_toast[i] = msg[i];
        i++;
    }
    s_toast[i] = 0;
    s_toast_until = now + ms;
    s_need_refresh = 1;
}

static void format_temp(char *buf, int16_t tx10)
{
    int neg = tx10 < 0;
    int v = neg ? -tx10 : tx10;
    sprintf(buf, "%s%d.%dC", neg ? "-" : "", v / 10, v % 10);
}

static void draw_header(void)
{
    char line[24];
    OLED_FillRect(0, 0, 128, 16, 1);
    OLED_DrawUtf8(2, 0, page_title(s_page), 1);
    sprintf(line, "%02u:%02u", s_dt.hour, s_dt.min);
    OLED_DrawText8x16(88, 0, line, 1);
}

static void draw_home(void)
{
    char buf[32];
    draw_header();

    if (!s_dht.valid) {
        OLED_DrawUtf8Centered(22, "传感器未就绪", 0);
        OLED_DrawUtf8Centered(42, "请检查 DHT11", 0);
        return;
    }

    format_temp(buf, s_dht.temp_x10);
    OLED_DrawText8x16(8, 18, buf, 0);
    sprintf(buf, "%u%%", s_dht.humi);
    OLED_DrawText8x16(80, 18, buf, 0);

    OLED_DrawUtf8(8, 36, "体感", 0);
    OLED_DrawUtf8(48, 36, s_cr.title, 0);

    OLED_DrawUtf8(8, 52, "评分", 0);
    OLED_DrawProgressBar(48, 54, 70, 8, s_cr.score);
}

static void draw_advice(void)
{
    draw_header();
    if (!s_dht.valid) {
        OLED_DrawUtf8Centered(28, s_cr.title, 0);
        OLED_DrawUtf8Centered(46, s_cr.advice, 0);
        return;
    }
    OLED_DrawUtf8Centered(20, s_cr.title, 0);
    OLED_DrawUtf8Centered(38, s_cr.advice, 0);

    char buf[28];
    sprintf(buf, "%d分", s_cr.score);
    OLED_DrawUtf8Centered(54, buf, 0);
}

static void draw_today(void)
{
    char buf[32];
    draw_header();
    if (s_stats.t_count == 0) {
        OLED_DrawUtf8Centered(30, "暂无今日数据", 0);
        return;
    }
    format_temp(buf, s_stats.t_max_x10);
    OLED_DrawUtf8(0, 18, "最高", 0);
    OLED_DrawText8x16(40, 18, buf, 0);

    format_temp(buf, s_stats.t_min_x10);
    OLED_DrawUtf8(0, 34, "最低", 0);
    OLED_DrawText8x16(40, 34, buf, 0);

    int avg_t = s_stats.t_sum_x10 / (int)s_stats.t_count;
    int avg_h = s_stats.h_count ? (s_stats.h_sum / s_stats.h_count) : 0;
    format_temp(buf, (int16_t)avg_t);
    OLED_DrawUtf8(0, 50, "平均", 0);
    OLED_DrawText8x16(40, 50, buf, 0);
    sprintf(buf, "%d%%", avg_h);
    OLED_DrawText8x16(96, 50, buf, 0);
}

static void draw_alarm(void)
{
    char buf[24];
    draw_header();
    const char *items[5] = {"温度低", "温度高", "湿度低", "湿度高", "报警开关"};
    int base = (s_cursor / 3) * 3;
    for (int row = 0; row < 3; row++) {
        int i = base + row;
        int y;
        int inv;
        if (i >= 5) {
            break;
        }
        y = 18 + row * 15;
        if (s_edit == EDIT_ALARM_ITEM && s_cursor == i) {
            inv = s_blink;
        } else if (s_cursor == i) {
            inv = 1;
        } else {
            inv = 0;
        }
        if (i < 4) {
            int val = (i == 0) ? s_cfg.temp_low :
                      (i == 1) ? s_cfg.temp_high :
                      (i == 2) ? s_cfg.humi_low : s_cfg.humi_high;
            sprintf(buf, "%s:%d", items[i], val);
        } else {
            sprintf(buf, "%s:%s", items[i], s_cfg.alarm_enable ? "开" : "关");
        }
        OLED_DrawUtf8(4, y, buf, inv);
    }
}

static void draw_clock(void)
{
    char buf[24];
    draw_header();
    const char *lab[6] = {"年", "月", "日", "时", "分", "秒"};
    int vals[6] = {s_dt.year, s_dt.month, s_dt.day, s_dt.hour, s_dt.min, s_dt.sec};
    int base = (s_cursor / 3) * 3;
    for (int row = 0; row < 3; row++) {
        int i = base + row;
        if (i >= 6) break;
        int inv = (s_cursor == i);
        if (s_edit == EDIT_CLOCK_ITEM && s_cursor == i) {
            inv = s_blink;
        }
        sprintf(buf, "%s:%d", lab[i], vals[i]);
        OLED_DrawUtf8(8, 18 + row * 15, buf, inv);
    }
}

static void draw_system(void)
{
    char buf[28];
    int inv;
    draw_header();

    inv = (s_cursor == 0) ? ((s_edit == EDIT_SYS_ITEM) ? s_blink : 1) : 0;
    OLED_DrawUtf8(4, 18, "息屏秒", inv);
    sprintf(buf, "%u", s_cfg.screen_timeout_sec);
    OLED_DrawText8x16(80, 18, buf, inv);

    inv = (s_cursor == 1) ? ((s_edit == EDIT_SYS_ITEM) ? s_blink : 1) : 0;
    OLED_DrawUtf8(4, 34, "夜间", inv);
    sprintf(buf, "%u", s_cfg.night_contrast);
    OLED_DrawText8x16(80, 34, buf, inv);

    if (s_cursor == 3) {
        OLED_DrawUtf8Centered(50, "确认保存", 1);
    } else {
        inv = (s_cursor == 2) ? ((s_edit == EDIT_SYS_ITEM) ? s_blink : 1) : 0;
        OLED_DrawUtf8(4, 50, "静音分", inv);
        sprintf(buf, "%u", s_cfg.mute_minutes);
        OLED_DrawText8x16(80, 50, buf, inv);
    }
}

static void ui_draw(uint32_t now)
{
    OLED_Clear();
    switch (s_page) {
    case PAGE_HOME: draw_home(); break;
    case PAGE_ADVICE: draw_advice(); break;
    case PAGE_TODAY: draw_today(); break;
    case PAGE_ALARM: draw_alarm(); break;
    case PAGE_CLOCK: draw_clock(); break;
    case PAGE_SYSTEM: draw_system(); break;
    default: break;
    }

    if (now < s_toast_until && s_toast[0]) {
        OLED_FillRect(0, 48, 128, 16, 1);
        OLED_DrawUtf8Centered(48, s_toast, 1);
    }
    OLED_Refresh();
    s_need_refresh = 0;
    s_last_draw_ms = now;
}

static void clamp_alarm(void)
{
    if (s_cfg.temp_low < 0) s_cfg.temp_low = 0;
    if (s_cfg.temp_low > 40) s_cfg.temp_low = 40;
    if (s_cfg.temp_high < 5) s_cfg.temp_high = 5;
    if (s_cfg.temp_high > 50) s_cfg.temp_high = 50;
    if (s_cfg.temp_low >= s_cfg.temp_high) s_cfg.temp_low = (int8_t)(s_cfg.temp_high - 1);
    if (s_cfg.humi_low > 90) s_cfg.humi_low = 90;
    if (s_cfg.humi_high < 10) s_cfg.humi_high = 10;
    if (s_cfg.humi_low >= s_cfg.humi_high) s_cfg.humi_low = (uint8_t)(s_cfg.humi_high - 1);
}

static void adjust_alarm(int dir)
{
    switch (s_cursor) {
    case 0: s_cfg.temp_low = (int8_t)(s_cfg.temp_low + dir); break;
    case 1: s_cfg.temp_high = (int8_t)(s_cfg.temp_high + dir); break;
    case 2: s_cfg.humi_low = (uint8_t)((int)s_cfg.humi_low + dir); break;
    case 3: s_cfg.humi_high = (uint8_t)((int)s_cfg.humi_high + dir); break;
    case 4: s_cfg.alarm_enable = s_cfg.alarm_enable ? 0 : 1; break;
    }
    clamp_alarm();
    s_dirty_cfg = 1;
}

static void adjust_clock(int dir)
{
    switch (s_cursor) {
    case 0: s_dt.year = (uint16_t)(s_dt.year + dir); if (s_dt.year < 2000) s_dt.year = 2000; if (s_dt.year > 2099) s_dt.year = 2099; break;
    case 1: s_dt.month = (uint8_t)(s_dt.month + dir); if (s_dt.month < 1) s_dt.month = 12; if (s_dt.month > 12) s_dt.month = 1; break;
    case 2: s_dt.day = (uint8_t)(s_dt.day + dir); if (s_dt.day < 1) s_dt.day = 28; if (s_dt.day > 31) s_dt.day = 1; break;
    case 3: s_dt.hour = (uint8_t)((s_dt.hour + dir + 24) % 24); break;
    case 4: s_dt.min = (uint8_t)((s_dt.min + dir + 60) % 60); break;
    case 5: s_dt.sec = (uint8_t)((s_dt.sec + dir + 60) % 60); break;
    }
}

static void adjust_sys(int dir)
{
    if (s_cursor == 0) {
        int v = (int)s_cfg.screen_timeout_sec + dir * 5;
        if (v < 0) v = 0;
        if (v > 240) v = 240;
        s_cfg.screen_timeout_sec = (uint8_t)v;
        s_dirty_cfg = 1;
    } else if (s_cursor == 1) {
        int v = (int)s_cfg.night_contrast + dir * 8;
        if (v < 8) v = 8;
        if (v > 255) v = 255;
        s_cfg.night_contrast = (uint8_t)v;
        OLED_SetContrast(s_cfg.night_contrast);
        s_dirty_cfg = 1;
    } else if (s_cursor == 2) {
        int v = (int)s_cfg.mute_minutes + dir * 5;
        if (v < 5) v = 5;
        if (v > 240) v = 240;
        s_cfg.mute_minutes = (uint16_t)v;
        s_dirty_cfg = 1;
    }
}

static void save_all(uint32_t now)
{
    if (s_page == PAGE_CLOCK) {
        RTC_Time_Set(&s_dt);
    }
    if (s_dirty_cfg || s_page == PAGE_SYSTEM) {
        Storage_SaveConfig(&s_cfg);
        s_dirty_cfg = 0;
    }
    if (s_dirty_stats) {
        Storage_SaveStats(&s_stats);
        s_dirty_stats = 0;
        s_last_stats_save_ms = now;
    }
    toast("保存成功", now, 1200);
}

void UI_Init(void)
{
    Storage_LoadConfig(&s_cfg);
    Storage_LoadStats(&s_stats);
    s_dht.valid = 0;
    s_cr.level = COMFORT_SENSOR_FAIL;
    s_cr.title = "开机自检";
    s_cr.advice = "正在采样";
    s_cr.score = 0;
    RTC_Time_Get(&s_dt);
    s_last_input_ms = 0;
    s_screen_on = 1;
    s_need_refresh = 1;
}

void UI_WakeScreen(uint32_t now_ms)
{
    s_last_input_ms = now_ms;
    if (!s_screen_on) {
        s_screen_on = 1;
        OLED_DisplayOn(1);
        if (s_dt.hour >= 22 || s_dt.hour < 7) {
            OLED_SetContrast(s_cfg.night_contrast);
        } else {
            OLED_SetContrast(0xCF);
        }
        s_need_refresh = 1;
    }
}

int UI_IsScreenOn(void)
{
    return s_screen_on;
}

AppConfig *UI_GetConfig(void)
{
    return &s_cfg;
}

DailyStats *UI_GetStats(void)
{
    return &s_stats;
}

void UI_NotifySensor(const Dht11Data *dht, const ComfortResult *cr)
{
    s_dht = *dht;
    s_cr = *cr;
    Comfort_UpdateStats(&s_stats, dht, s_dt.year, s_dt.month, s_dt.day);
    s_dirty_stats = 1;
    s_need_refresh = 1;
}

void UI_OnKey(uint8_t key_id, uint8_t event)
{
    uint32_t now = millis();
    UI_WakeScreen(now);
    LED_SetMode(LED_ID_0, LED_MODE_BLINK_ONCE);

    /* Global: long KEY1 = mute alarm */
    if (key_id == KEY_ID_1 && event == KEY_EVT_LONG) {
        s_mute_until_ms = now + (uint32_t)s_cfg.mute_minutes * 60000UL;
        toast("已静音", now, 1000);
        return;
    }

    /* WK_UP short: exit edit, or next page */
    if (key_id == KEY_ID_WKUP && event == KEY_EVT_SHORT) {
        if (s_edit != EDIT_NONE) {
            s_edit = EDIT_NONE;
            toast("退出编辑", now, 800);
        } else {
            s_page = (PageId)((s_page + 1) % PAGE_COUNT);
            s_cursor = 0;
        }
        s_need_refresh = 1;
        return;
    }

    /* WK_UP long: jump home */
    if (key_id == KEY_ID_WKUP && event == KEY_EVT_LONG) {
        s_page = PAGE_HOME;
        s_edit = EDIT_NONE;
        s_cursor = 0;
        s_need_refresh = 1;
        return;
    }

    /* KEY0: confirm / enter edit / next item */
    if (key_id == KEY_ID_0 && (event == KEY_EVT_SHORT || event == KEY_EVT_REPEAT)) {
        if (s_page == PAGE_HOME || s_page == PAGE_ADVICE || s_page == PAGE_TODAY) {
            if (event == KEY_EVT_SHORT) {
                s_page = (PageId)((s_page + 1) % PAGE_COUNT);
                s_cursor = 0;
            }
            s_need_refresh = 1;
            return;
        }

        if (s_page == PAGE_ALARM) {
            if (s_edit == EDIT_NONE) {
                if (event == KEY_EVT_SHORT) {
                    s_edit = EDIT_ALARM_ITEM;
                }
            } else if (event == KEY_EVT_SHORT || event == KEY_EVT_REPEAT) {
                adjust_alarm(+1);
            }
            s_need_refresh = 1;
            return;
        }

        if (s_page == PAGE_CLOCK) {
            if (s_edit == EDIT_NONE) {
                if (event == KEY_EVT_SHORT) s_edit = EDIT_CLOCK_ITEM;
            } else if (event == KEY_EVT_SHORT || event == KEY_EVT_REPEAT) {
                adjust_clock(+1);
            }
            s_need_refresh = 1;
            return;
        }

        if (s_page == PAGE_SYSTEM) {
            if (s_cursor == 3 && event == KEY_EVT_SHORT) {
                save_all(now);
                s_edit = EDIT_NONE;
            } else if (s_edit == EDIT_NONE && event == KEY_EVT_SHORT) {
                s_edit = EDIT_SYS_ITEM;
            } else if (s_edit == EDIT_SYS_ITEM && (event == KEY_EVT_SHORT || event == KEY_EVT_REPEAT)) {
                adjust_sys(+1);
            }
            s_need_refresh = 1;
            return;
        }
    }

    /* KEY0 long on setting pages: save */
    if (key_id == KEY_ID_0 && event == KEY_EVT_LONG) {
        if (s_page == PAGE_ALARM || s_page == PAGE_CLOCK || s_page == PAGE_SYSTEM) {
            save_all(now);
            s_edit = EDIT_NONE;
            s_need_refresh = 1;
        }
        return;
    }

    /* KEY1 short: back / prev cursor / decrease */
    if (key_id == KEY_ID_1 && (event == KEY_EVT_SHORT || event == KEY_EVT_REPEAT)) {
        if (s_edit != EDIT_NONE) {
            if (s_page == PAGE_ALARM) adjust_alarm(-1);
            else if (s_page == PAGE_CLOCK) adjust_clock(-1);
            else if (s_page == PAGE_SYSTEM) adjust_sys(-1);
            s_need_refresh = 1;
            return;
        }

        if (s_page == PAGE_ALARM) {
            s_cursor = (s_cursor + 1) % 5;
        } else if (s_page == PAGE_CLOCK) {
            s_cursor = (s_cursor + 1) % 6;
        } else if (s_page == PAGE_SYSTEM) {
            s_cursor = (s_cursor + 1) % 4;
        } else {
            s_page = (PageId)((s_page + PAGE_COUNT - 1) % PAGE_COUNT);
            s_cursor = 0;
        }
        s_need_refresh = 1;
        return;
    }
}

void UI_Tick(uint32_t now_ms)
{
    static uint8_t last_sec = 255;
    RTC_Time_Get(&s_dt);

    /* blink for edit cursor */
    uint8_t blink = (uint8_t)((now_ms / 300U) & 1U);
    if (blink != s_blink) {
        s_blink = blink;
        if (s_edit != EDIT_NONE) {
            s_need_refresh = 1;
        }
    }

    if (s_dt.sec != last_sec) {
        last_sec = s_dt.sec;
        s_need_refresh = 1;
        /* night contrast auto */
        if (s_screen_on) {
            if (s_dt.hour >= 22 || s_dt.hour < 7) {
                OLED_SetContrast(s_cfg.night_contrast);
            } else {
                OLED_SetContrast(0xCF);
            }
        }
    }

    /* screen timeout */
    if (s_screen_on && s_cfg.screen_timeout_sec > 0) {
        if ((now_ms - s_last_input_ms) >= (uint32_t)s_cfg.screen_timeout_sec * 1000UL) {
            s_screen_on = 0;
            OLED_DisplayOn(0);
        }
    }

    /* LED alarm / heartbeat */
    int muted = (now_ms < s_mute_until_ms);
    if (!s_dht.valid) {
        LED_SetMode(LED_ID_1, LED_MODE_BLINK_FAST);
        LED_SetMode(LED_ID_0, LED_MODE_BLINK_SLOW);
    } else if (s_cr.alarm && s_cfg.alarm_enable && !muted) {
        LED_SetMode(LED_ID_1, LED_MODE_BLINK_FAST);
        LED_SetMode(LED_ID_0, LED_MODE_BLINK_SLOW);
    } else {
        LED_SetMode(LED_ID_1, LED_MODE_OFF);
        LED_SetMode(LED_ID_0, s_screen_on ? LED_MODE_BLINK_SLOW : LED_MODE_OFF);
    }

    /* periodic stats save every 10 min */
    if (s_dirty_stats && (now_ms - s_last_stats_save_ms) > 600000UL) {
        Storage_SaveStats(&s_stats);
        s_dirty_stats = 0;
        s_last_stats_save_ms = now_ms;
    }

    if (s_screen_on && (s_need_refresh || (now_ms - s_last_draw_ms) > 1000U)) {
        ui_draw(now_ms);
    }
}
