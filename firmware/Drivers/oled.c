#include "oled.h"
#include "board_config.h"
#include "gpio_util.h"
#include "delay.h"
#include "font.h"
#include <string.h>

/*
 * 7-pin 0.96" SSD1306 OLED — SPI
 * 1 GND
 * 2 VCC 3.3V
 * 3 SCL  -> PB8
 * 4 SDI  -> PB9
 * 5 RES  -> PB14 (required for reliable bring-up)
 * 6 A0   -> PB12 (DC)
 * 7 CS   -> PB13
 */

#define OLED_WIDTH  128
#define OLED_HEIGHT 64
#define OLED_PAGES  8

#ifndef OLED_COL_OFFSET
#define OLED_COL_OFFSET 0 /* set 2 for some SH1106 modules */
#endif

static uint8_t s_fb[OLED_WIDTH * OLED_HEIGHT / 8];

static void oled_cs(int level)
{
    GPIO_WritePin(OLED_CS_PORT, OLED_CS_PIN, level);
}

static void oled_dc(int level)
{
    GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, level);
}

static void oled_rst(int level)
{
    GPIO_WritePin(OLED_RST_PORT, OLED_RST_PIN, level);
}

static void oled_scl(int level)
{
    GPIO_WritePin(OLED_SCL_PORT, OLED_SCL_PIN, level);
}

static void oled_sda(int level)
{
    GPIO_WritePin(OLED_SDI_PORT, OLED_SDI_PIN, level);
}

static void spi_delay(void)
{
    /* Short settle for soft-SPI; keep tiny for refresh speed */
    __asm volatile("nop");
    __asm volatile("nop");
    __asm volatile("nop");
    __asm volatile("nop");
}

static void spi_write_byte(uint8_t data)
{
    for (int i = 0; i < 8; i++) {
        oled_scl(0);
        oled_sda((data & 0x80) ? 1 : 0);
        spi_delay();
        oled_scl(1);
        spi_delay();
        data <<= 1;
    }
    oled_scl(0);
}

static void oled_write_cmd(uint8_t cmd)
{
    oled_dc(0);
    oled_cs(0);
    spi_write_byte(cmd);
    oled_cs(1);
}

static void oled_write_cmd2(uint8_t c1, uint8_t c2)
{
    oled_dc(0);
    oled_cs(0);
    spi_write_byte(c1);
    spi_write_byte(c2);
    oled_cs(1);
}

static void oled_write_data(const uint8_t *data, uint16_t len)
{
    oled_dc(1);
    oled_cs(0);
    for (uint16_t i = 0; i < len; i++) {
        spi_write_byte(data[i]);
    }
    oled_cs(1);
}

void OLED_Init(void)
{
    GPIO_ConfigPin(OLED_SCL_PORT, OLED_SCL_PIN, GPIO_MODE_OUT_PP_50MHZ);
    GPIO_ConfigPin(OLED_SDI_PORT, OLED_SDI_PIN, GPIO_MODE_OUT_PP_50MHZ);
    GPIO_ConfigPin(OLED_DC_PORT, OLED_DC_PIN, GPIO_MODE_OUT_PP_50MHZ);
    GPIO_ConfigPin(OLED_CS_PORT, OLED_CS_PIN, GPIO_MODE_OUT_PP_50MHZ);
    GPIO_ConfigPin(OLED_RST_PORT, OLED_RST_PIN, GPIO_MODE_OUT_PP_50MHZ);

    oled_cs(1);
    oled_dc(1);
    oled_scl(0);
    oled_sda(1);
    oled_rst(1);

    /* Hardware reset pulse — critical when RES was previously floating */
    Delay_ms(20);
    oled_rst(0);
    Delay_ms(20);
    oled_rst(1);
    Delay_ms(100);

    oled_write_cmd(0xAE);
    oled_write_cmd2(0xD5, 0x80);
    oled_write_cmd2(0xA8, 0x3F);
    oled_write_cmd2(0xD3, 0x00);
    oled_write_cmd(0x40);
    oled_write_cmd2(0x8D, 0x14);      /* internal charge pump */
    oled_write_cmd2(0x20, 0x02);      /* page addressing */
    oled_write_cmd(0xA1);
    oled_write_cmd(0xC8);
    oled_write_cmd2(0xDA, 0x12);
    oled_write_cmd2(0x81, 0xCF);
    oled_write_cmd2(0xD9, 0xF1);
    oled_write_cmd2(0xDB, 0x40);
    oled_write_cmd(0xA4);
    oled_write_cmd(0xA6);
    oled_write_cmd(0xAF);
    Delay_ms(10);

    OLED_Clear();
    OLED_Refresh();
}

void OLED_Clear(void)
{
    memset(s_fb, 0, sizeof(s_fb));
}

void OLED_Refresh(void)
{
    for (uint8_t page = 0; page < OLED_PAGES; page++) {
        oled_write_cmd((uint8_t)(0xB0 + page));
        oled_write_cmd((uint8_t)(0x00 + (OLED_COL_OFFSET & 0x0F)));
        oled_write_cmd((uint8_t)(0x10 + ((OLED_COL_OFFSET >> 4) & 0x0F)));
        oled_write_data(&s_fb[page * OLED_WIDTH], OLED_WIDTH);
    }
}

void OLED_SetPixel(int x, int y, int on)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) {
        return;
    }
    uint16_t idx = (uint16_t)(x + (y / 8) * OLED_WIDTH);
    uint8_t bit = (uint8_t)(1U << (y & 7));
    if (on) {
        s_fb[idx] |= bit;
    } else {
        s_fb[idx] &= (uint8_t)~bit;
    }
}

void OLED_FillRect(int x, int y, int w, int h, int on)
{
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            OLED_SetPixel(xx, yy, on);
        }
    }
}

void OLED_DrawHLine(int x, int y, int w, int on)
{
    for (int i = 0; i < w; i++) {
        OLED_SetPixel(x + i, y, on);
    }
}

void OLED_DrawVLine(int x, int y, int h, int on)
{
    for (int i = 0; i < h; i++) {
        OLED_SetPixel(x, y + i, on);
    }
}

void OLED_DrawRect(int x, int y, int w, int h, int on)
{
    OLED_DrawHLine(x, y, w, on);
    OLED_DrawHLine(x, y + h - 1, w, on);
    OLED_DrawVLine(x, y, h, on);
    OLED_DrawVLine(x + w - 1, y, h, on);
}

static void draw_bitmap_vertical(int x, int y, const uint8_t *bmp, int w, int h, int inv)
{
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int on;
            if (w == 8) {
                on = (bmp[row] & (0x80 >> col)) ? 1 : 0;
            } else {
                int byte_index = row * 2 + (col / 8);
                int bit = 0x80 >> (col & 7);
                on = (bmp[byte_index] & bit) ? 1 : 0;
            }
            if (inv) {
                on = !on;
            }
            if (on) {
                OLED_SetPixel(x + col, y + row, 1);
            } else if (inv) {
                OLED_SetPixel(x + col, y + row, 0);
            }
        }
    }
}

void OLED_DrawChar8x16(int x, int y, char c, int inv)
{
    if (inv) {
        OLED_FillRect(x, y, 8, 16, 1);
    }
    draw_bitmap_vertical(x, y, Font_GetAscii8x16(c), 8, 16, inv);
}

void OLED_DrawText8x16(int x, int y, const char *s, int inv)
{
    while (*s) {
        OLED_DrawChar8x16(x, y, *s++, inv);
        x += 8;
        if (x > 120) {
            break;
        }
    }
}

int OLED_DrawUtf8(int x, int y, const char *utf8, int inv)
{
    int start = x;
    while (*utf8) {
        uint32_t cp;
        int n = Font_Utf8Next(utf8, &cp);
        if (n <= 0) {
            break;
        }
        utf8 += n;
        if (cp < 0x80) {
            OLED_DrawChar8x16(x, y, (char)cp, inv);
            x += 8;
        } else {
            const uint8_t *bmp = Font_GetZh16x16(cp);
            if (inv) {
                OLED_FillRect(x, y, 16, 16, 1);
            }
            if (bmp) {
                draw_bitmap_vertical(x, y, bmp, 16, 16, inv);
            } else {
                OLED_DrawChar8x16(x, y, '?', inv);
            }
            x += 16;
        }
        if (x > 127) {
            break;
        }
    }
    return x - start;
}

int OLED_TextWidthUtf8(const char *utf8)
{
    int w = 0;
    while (*utf8) {
        uint32_t cp;
        int n = Font_Utf8Next(utf8, &cp);
        if (n <= 0) {
            break;
        }
        utf8 += n;
        w += (cp < 0x80) ? 8 : 16;
    }
    return w;
}

void OLED_DrawUtf8Centered(int y, const char *utf8, int inv)
{
    int w = OLED_TextWidthUtf8(utf8);
    int x = (OLED_WIDTH - w) / 2;
    if (x < 0) {
        x = 0;
    }
    OLED_DrawUtf8(x, y, utf8, inv);
}

void OLED_SetContrast(uint8_t contrast)
{
    oled_write_cmd2(0x81, contrast);
}

void OLED_DisplayOn(int on)
{
    oled_write_cmd(on ? 0xAF : 0xAE);
}

void OLED_DrawProgressBar(int x, int y, int w, int h, int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    OLED_DrawRect(x, y, w, h, 1);
    int fill = (w - 2) * percent / 100;
    if (fill > 0) {
        OLED_FillRect(x + 1, y + 1, fill, h - 2, 1);
    }
}
