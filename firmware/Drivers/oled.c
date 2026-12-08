#include "oled.h"
#include "board_config.h"
#include "gpio_util.h"
#include "delay.h"
#include "font.h"
#include <string.h>

/*
 * 0.96" SSD1306 OLED — I2C interface (4-pin: GND/VCC/SCL/SDA)
 * Default wiring: SCL=PB6, SDA=PB7, addr 0x3C (8-bit 0x78)
 * Soft-I2C so it works even if hardware I2C1 is busy/misconfigured.
 */

#define OLED_WIDTH  128
#define OLED_HEIGHT 64
#define OLED_PAGES  8

#ifndef OLED_COL_OFFSET
#define OLED_COL_OFFSET 0 /* set 2 for some SH1106 modules */
#endif

static uint8_t s_fb[OLED_WIDTH * OLED_HEIGHT / 8];
static uint8_t s_i2c_addr = OLED_I2C_ADDR;

/* ---- Soft I2C bit-bang ---- */

static void i2c_scl(int v)
{
    GPIO_WritePin(OLED_I2C_SCL_PORT, OLED_I2C_SCL_PIN, v);
}

static void i2c_sda(int v)
{
    GPIO_WritePin(OLED_I2C_SDA_PORT, OLED_I2C_SDA_PIN, v);
}

static void i2c_delay(void)
{
    Delay_us(2);
}

static void i2c_start(void)
{
    i2c_sda(1);
    i2c_scl(1);
    i2c_delay();
    i2c_sda(0);
    i2c_delay();
    i2c_scl(0);
    i2c_delay();
}

static void i2c_stop(void)
{
    i2c_sda(0);
    i2c_scl(0);
    i2c_delay();
    i2c_scl(1);
    i2c_delay();
    i2c_sda(1);
    i2c_delay();
}

static int i2c_write_byte(uint8_t byte)
{
    for (int i = 0; i < 8; i++) {
        i2c_sda((byte & 0x80) ? 1 : 0);
        i2c_delay();
        i2c_scl(1);
        i2c_delay();
        i2c_scl(0);
        byte <<= 1;
    }
    /* ACK: release SDA, read */
    i2c_sda(1);
    GPIO_ConfigPin(OLED_I2C_SDA_PORT, OLED_I2C_SDA_PIN, GPIO_MODE_IN_FLOATING);
    i2c_delay();
    i2c_scl(1);
    i2c_delay();
    int ack = !GPIO_ReadPin(OLED_I2C_SDA_PORT, OLED_I2C_SDA_PIN);
    i2c_scl(0);
    GPIO_ConfigPin(OLED_I2C_SDA_PORT, OLED_I2C_SDA_PIN, GPIO_MODE_OUT_OD_50MHZ);
    i2c_sda(1);
    return ack;
}

static int i2c_send(uint8_t ctrl, const uint8_t *data, uint16_t len)
{
    i2c_start();
    if (!i2c_write_byte(s_i2c_addr)) {
        i2c_stop();
        return -1;
    }
    if (!i2c_write_byte(ctrl)) {
        i2c_stop();
        return -1;
    }
    for (uint16_t i = 0; i < len; i++) {
        if (!i2c_write_byte(data[i])) {
            i2c_stop();
            return -1;
        }
    }
    i2c_stop();
    return 0;
}

static void oled_write_cmd(uint8_t cmd)
{
    i2c_send(0x00, &cmd, 1);
}

static void oled_write_cmd2(uint8_t c1, uint8_t c2)
{
    uint8_t buf[2] = {c1, c2};
    i2c_send(0x00, buf, 2);
}

static void oled_write_data(const uint8_t *data, uint16_t len)
{
    /* Chunk to keep soft-I2C transfers reasonable */
    while (len > 0) {
        uint16_t n = (len > 16) ? 16 : len;
        i2c_send(0x40, data, n);
        data += n;
        len = (uint16_t)(len - n);
    }
}

static int i2c_probe(uint8_t addr)
{
    i2c_start();
    int ack = i2c_write_byte(addr);
    i2c_stop();
    return ack;
}

void OLED_Init(void)
{
    /* Open-drain outputs with external module pull-ups */
    GPIO_ConfigPin(OLED_I2C_SCL_PORT, OLED_I2C_SCL_PIN, GPIO_MODE_OUT_OD_50MHZ);
    GPIO_ConfigPin(OLED_I2C_SDA_PORT, OLED_I2C_SDA_PIN, GPIO_MODE_OUT_OD_50MHZ);
    i2c_scl(1);
    i2c_sda(1);
    Delay_ms(100); /* panel power settle */

    /* Probe common 7-bit addresses 0x3C / 0x3D */
    if (i2c_probe(0x78)) {
        s_i2c_addr = 0x78;
    } else if (i2c_probe(0x7A)) {
        s_i2c_addr = 0x7A;
    } else {
        s_i2c_addr = OLED_I2C_ADDR; /* still try default commands */
    }

    oled_write_cmd(0xAE);             /* display off */
    oled_write_cmd2(0xD5, 0x80);      /* clock */
    oled_write_cmd2(0xA8, 0x3F);      /* multiplex 1/64 */
    oled_write_cmd2(0xD3, 0x00);      /* display offset */
    oled_write_cmd(0x40);             /* start line 0 */
    oled_write_cmd2(0x8D, 0x14);      /* charge pump on */
    oled_write_cmd2(0x20, 0x02);      /* page addressing (most compatible) */
    oled_write_cmd(0xA1);             /* seg remap */
    oled_write_cmd(0xC8);             /* COM scan remap */
    oled_write_cmd2(0xDA, 0x12);      /* COM pins */
    oled_write_cmd2(0x81, 0xCF);      /* contrast */
    oled_write_cmd2(0xD9, 0xF1);      /* precharge */
    oled_write_cmd2(0xDB, 0x40);      /* VCOMH */
    oled_write_cmd(0xA4);             /* resume RAM */
    oled_write_cmd(0xA6);             /* normal (not inverted) */
    oled_write_cmd(0xAF);             /* display on */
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
