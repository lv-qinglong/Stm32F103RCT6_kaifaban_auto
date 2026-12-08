#include "storage.h"
#include "board_config.h"

typedef struct {
    AppConfig cfg;
    DailyStats stats;
} PersistBlock;

static uint16_t crc16(const uint8_t *data, uint32_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            if (crc & 1) {
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
}

static void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static void flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) {
    }
}

static int flash_erase_page(uint32_t addr)
{
    flash_wait();
    FLASH->CR |= FLASH_CR_PER;
    FLASH->AR = addr;
    FLASH->CR |= FLASH_CR_STRT;
    flash_wait();
    FLASH->CR &= ~FLASH_CR_PER;
    return (FLASH->SR & FLASH_SR_EOP) ? 0 : -1;
}

static int flash_program_halfword(uint32_t addr, uint16_t data)
{
    flash_wait();
    FLASH->CR |= FLASH_CR_PG;
    *(__IO uint16_t *)addr = data;
    flash_wait();
    FLASH->CR &= ~FLASH_CR_PG;
    return (*(__IO uint16_t *)addr == data) ? 0 : -1;
}

static int flash_write_block(uint32_t addr, const void *src, uint32_t len)
{
    flash_unlock();
    if (flash_erase_page(addr) != 0) {
        flash_lock();
        return -1;
    }
    const uint16_t *p = (const uint16_t *)src;
    uint32_t words = (len + 1U) / 2U;
    for (uint32_t i = 0; i < words; i++) {
        if (flash_program_halfword(addr + i * 2U, p[i]) != 0) {
            flash_lock();
            return -1;
        }
    }
    flash_lock();
    return 0;
}

void Storage_DefaultConfig(AppConfig *cfg)
{
    cfg->magic = CONFIG_MAGIC;
    cfg->temp_low = DEFAULT_TEMP_LOW_C;
    cfg->temp_high = DEFAULT_TEMP_HIGH_C;
    cfg->humi_low = DEFAULT_HUMI_LOW_PCT;
    cfg->humi_high = DEFAULT_HUMI_HIGH_PCT;
    cfg->screen_timeout_sec = SCREEN_TIMEOUT_SEC_DEF;
    cfg->night_contrast = 0x20;
    cfg->alarm_enable = 1;
    cfg->reserved0 = 0;
    cfg->mute_minutes = ALARM_MUTE_MIN_DEF;
    cfg->crc = 0;
    cfg->crc = crc16((const uint8_t *)cfg, sizeof(AppConfig) - sizeof(uint16_t));
}

void Storage_ResetStats(DailyStats *st, uint16_t year, uint8_t month, uint8_t day)
{
    st->magic = CONFIG_MAGIC;
    st->year = year;
    st->month = month;
    st->day = day;
    st->t_min_x10 = 999;
    st->t_max_x10 = -999;
    st->t_sum_x10 = 0;
    st->t_count = 0;
    st->h_min = 100;
    st->h_max = 0;
    st->h_sum = 0;
    st->h_count = 0;
    st->crc = 0;
    st->crc = crc16((const uint8_t *)st, sizeof(DailyStats) - sizeof(uint16_t));
}

void Storage_Init(void)
{
    /* nothing; lazy load */
}

void Storage_LoadConfig(AppConfig *cfg)
{
    const PersistBlock *blk = (const PersistBlock *)CONFIG_FLASH_ADDR;
    AppConfig tmp = blk->cfg;
    uint16_t expect = tmp.crc;
    tmp.crc = 0;
    uint16_t got = crc16((const uint8_t *)&tmp, sizeof(AppConfig) - sizeof(uint16_t));
    if (tmp.magic == CONFIG_MAGIC && expect == got) {
        tmp.crc = expect;
        *cfg = tmp;
    } else {
        Storage_DefaultConfig(cfg);
    }
}

int Storage_SaveConfig(const AppConfig *cfg)
{
    PersistBlock blk;
    const PersistBlock *old = (const PersistBlock *)CONFIG_FLASH_ADDR;
    blk.cfg = *cfg;
    blk.cfg.magic = CONFIG_MAGIC;
    blk.cfg.crc = 0;
    blk.cfg.crc = crc16((const uint8_t *)&blk.cfg, sizeof(AppConfig) - sizeof(uint16_t));
    blk.stats = old->stats;
    return flash_write_block(CONFIG_FLASH_ADDR, &blk, sizeof(blk));
}

void Storage_LoadStats(DailyStats *st)
{
    const PersistBlock *blk = (const PersistBlock *)CONFIG_FLASH_ADDR;
    DailyStats tmp = blk->stats;
    uint16_t expect = tmp.crc;
    tmp.crc = 0;
    uint16_t got = crc16((const uint8_t *)&tmp, sizeof(DailyStats) - sizeof(uint16_t));
    if (tmp.magic == CONFIG_MAGIC && expect == got) {
        tmp.crc = expect;
        *st = tmp;
    } else {
        Storage_ResetStats(st, 2026, 1, 1);
    }
}

int Storage_SaveStats(const DailyStats *st)
{
    PersistBlock blk;
    const PersistBlock *old = (const PersistBlock *)CONFIG_FLASH_ADDR;
    blk.cfg = old->cfg;
    if (blk.cfg.magic != CONFIG_MAGIC) {
        Storage_DefaultConfig(&blk.cfg);
    }
    blk.stats = *st;
    blk.stats.magic = CONFIG_MAGIC;
    blk.stats.crc = 0;
    blk.stats.crc = crc16((const uint8_t *)&blk.stats, sizeof(DailyStats) - sizeof(uint16_t));
    return flash_write_block(CONFIG_FLASH_ADDR, &blk, sizeof(blk));
}
