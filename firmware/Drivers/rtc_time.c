#include "rtc_time.h"
#include "board_config.h"
#include "delay.h"

#define BKP_MAGIC 0xA5A5U
#define SECS_PER_DAY 86400UL

static const uint8_t s_mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};

static int is_leap(uint16_t y)
{
    return ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
}

static uint8_t month_days(uint16_t y, uint8_t m)
{
    if (m == 2 && is_leap(y)) {
        return 29;
    }
    if (m < 1 || m > 12) {
        return 30;
    }
    return s_mdays[m - 1];
}

static int wait_rtoff(void)
{
    uint32_t t = 0;
    while ((RTC->CRL & RTC_CRL_RTOFF) == 0) {
        if (++t > 2000000UL) {
            return -1;
        }
    }
    return 0;
}

static void rtc_enter_cfg(void)
{
    (void)wait_rtoff();
    RTC->CRL |= RTC_CRL_CNF;
}

static void rtc_exit_cfg(void)
{
    RTC->CRL &= (uint16_t)~RTC_CRL_CNF;
    (void)wait_rtoff();
}

static uint32_t rtc_get_cnt(void)
{
    uint16_t high1 = (uint16_t)RTC->CNTH;
    uint16_t low = (uint16_t)RTC->CNTL;
    uint16_t high2 = (uint16_t)RTC->CNTH;
    if (high1 != high2) {
        low = (uint16_t)RTC->CNTL;
        high1 = high2;
    }
    return ((uint32_t)high1 << 16) | low;
}

static void rtc_set_cnt(uint32_t cnt)
{
    rtc_enter_cfg();
    RTC->CNTH = (uint16_t)(cnt >> 16);
    RTC->CNTL = (uint16_t)(cnt & 0xFFFFU);
    rtc_exit_cfg();
}

static void counter_to_dt(uint32_t cnt, RtcDateTime *dt)
{
    uint32_t days = cnt / SECS_PER_DAY;
    uint32_t tod = cnt % SECS_PER_DAY;
    dt->hour = (uint8_t)(tod / 3600U);
    dt->min = (uint8_t)((tod % 3600U) / 60U);
    dt->sec = (uint8_t)(tod % 60U);

    /* 1970-01-01 was Thursday; we store from 2000-01-01 which is Saturday */
    dt->wday = (uint8_t)((days + 6U) % 7U);

    uint16_t year = 2000;
    while (1) {
        uint32_t diy = is_leap(year) ? 366U : 365U;
        if (days >= diy) {
            days -= diy;
            year++;
        } else {
            break;
        }
    }
    dt->year = year;
    uint8_t month = 1;
    while (month <= 12) {
        uint8_t md = month_days(year, month);
        if (days >= md) {
            days -= md;
            month++;
        } else {
            break;
        }
    }
    dt->month = month;
    dt->day = (uint8_t)(days + 1U);
}

static uint32_t dt_to_counter(const RtcDateTime *dt)
{
    uint32_t days = 0;
    for (uint16_t y = 2000; y < dt->year; y++) {
        days += is_leap(y) ? 366U : 365U;
    }
    for (uint8_t m = 1; m < dt->month; m++) {
        days += month_days(dt->year, m);
    }
    days += (uint32_t)(dt->day - 1U);
    return days * SECS_PER_DAY +
           (uint32_t)dt->hour * 3600U +
           (uint32_t)dt->min * 60U +
           dt->sec;
}

static void rtc_select_clock(void)
{
    uint32_t t;

    /* Prefer LSE; fall back to LSI so boot never hangs. */
    RCC->BDCR |= RCC_BDCR_LSEON;
    t = 0;
    while (((RCC->BDCR & RCC_BDCR_LSERDY) == 0) && (t++ < 1000000U)) {
    }

    if (RCC->BDCR & RCC_BDCR_LSERDY) {
        RCC->BDCR = (RCC->BDCR & ~(0x3U << 8)) | RCC_BDCR_RTCSEL_LSE | RCC_BDCR_RTCEN;
        rtc_enter_cfg();
        RTC->PRLH = 0;
        RTC->PRLL = 32767;
        rtc_exit_cfg();
        return;
    }

    RCC->CSR |= RCC_CSR_LSION;
    t = 0;
    while (((RCC->CSR & RCC_CSR_LSIRDY) == 0) && (t++ < 200000U)) {
    }
    RCC->BDCR = (RCC->BDCR & ~(0x3U << 8)) | RCC_BDCR_RTCSEL_LSI | RCC_BDCR_RTCEN;
    rtc_enter_cfg();
    RTC->PRLH = 0;
    RTC->PRLL = 39999;
    rtc_exit_cfg();
}

void RTC_Time_Init(void)
{
    uint32_t t;

    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    PWR->CR |= PWR_CR_DBP;

    if (BKP->DR1 != BKP_MAGIC) {
        RCC->BDCR |= RCC_BDCR_BDRST;
        RCC->BDCR &= ~RCC_BDCR_BDRST;
        rtc_select_clock();

        RtcDateTime dt = {
            .year = 2026, .month = 3, .day = 24,
            .hour = 8, .min = 0, .sec = 0, .wday = 2
        };
        rtc_set_cnt(dt_to_counter(&dt));
        BKP->DR1 = BKP_MAGIC;
    } else {
        if ((RCC->BDCR & RCC_BDCR_RTCEN) == 0) {
            RCC->BDCR |= RCC_BDCR_RTCEN;
        }
        /* If RTC clock source missing, re-init instead of infinite wait */
        RTC->CRL &= (uint16_t)~RTC_CRL_RSF;
        t = 0;
        while ((RTC->CRL & RTC_CRL_RSF) == 0) {
            if (++t > 2000000UL) {
                RCC->BDCR |= RCC_BDCR_BDRST;
                RCC->BDCR &= ~RCC_BDCR_BDRST;
                rtc_select_clock();
                BKP->DR1 = BKP_MAGIC;
                break;
            }
        }
    }
}

void RTC_Time_Get(RtcDateTime *dt)
{
    counter_to_dt(rtc_get_cnt(), dt);
}

void RTC_Time_Set(const RtcDateTime *dt)
{
    rtc_set_cnt(dt_to_counter(dt));
    BKP->DR1 = BKP_MAGIC;
}

uint32_t RTC_Time_GetCounter(void)
{
    return rtc_get_cnt();
}

int RTC_Time_IsValid(void)
{
    return BKP->DR1 == BKP_MAGIC;
}
