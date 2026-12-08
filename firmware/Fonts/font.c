#include "font.h"

const uint8_t *Font_GetAscii8x16(char c)
{
    if (c < 0x20 || c > 0x7E) {
        c = '?';
    }
    return font8x16_ascii[(int)c - 0x20];
}

const uint8_t *Font_GetZh16x16(uint32_t codepoint)
{
    uint16_t lo = 0;
    uint16_t hi = font16_zh_count;
    while (lo < hi) {
        uint16_t mid = (uint16_t)((lo + hi) / 2);
        uint16_t code = font16_zh_code[mid];
        if (code == codepoint) {
            return font16_zh_bitmap[mid];
        }
        if (code < codepoint) {
            lo = (uint16_t)(mid + 1);
        } else {
            hi = mid;
        }
    }
    return 0;
}

int Font_Utf8Next(const char *s, uint32_t *codepoint)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] == 0) {
        *codepoint = 0;
        return 0;
    }
    if (p[0] < 0x80) {
        *codepoint = p[0];
        return 1;
    }
    if ((p[0] & 0xE0) == 0xC0) {
        *codepoint = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
        return 2;
    }
    if ((p[0] & 0xF0) == 0xE0) {
        *codepoint = ((uint32_t)(p[0] & 0x0F) << 12) |
                     ((uint32_t)(p[1] & 0x3F) << 6) |
                     (p[2] & 0x3F);
        return 3;
    }
    if ((p[0] & 0xF8) == 0xF0) {
        *codepoint = ((uint32_t)(p[0] & 0x07) << 18) |
                     ((uint32_t)(p[1] & 0x3F) << 12) |
                     ((uint32_t)(p[2] & 0x3F) << 6) |
                     (p[3] & 0x3F);
        return 4;
    }
    *codepoint = '?';
    return 1;
}
