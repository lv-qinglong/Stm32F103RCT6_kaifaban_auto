#ifndef FONT_H
#define FONT_H

#include <stdint.h>

extern const uint8_t font8x16_ascii[95][16];
extern const uint16_t font16_zh_count;
extern const uint16_t font16_zh_code[];
extern const uint8_t font16_zh_bitmap[][32];

const uint8_t *Font_GetAscii8x16(char c);
const uint8_t *Font_GetZh16x16(uint32_t codepoint);
int Font_Utf8Next(const char *s, uint32_t *codepoint);

#endif
