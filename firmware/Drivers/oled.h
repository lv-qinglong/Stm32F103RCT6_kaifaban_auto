#ifndef OLED_H
#define OLED_H

#include <stdint.h>

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_SetPixel(int x, int y, int on);
void OLED_FillRect(int x, int y, int w, int h, int on);
void OLED_DrawHLine(int x, int y, int w, int on);
void OLED_DrawVLine(int x, int y, int h, int on);
void OLED_DrawRect(int x, int y, int w, int h, int on);
void OLED_DrawChar8x16(int x, int y, char c, int inv);
void OLED_DrawText8x16(int x, int y, const char *s, int inv);
int OLED_DrawUtf8(int x, int y, const char *utf8, int inv);
int OLED_TextWidthUtf8(const char *utf8);
void OLED_DrawUtf8Centered(int y, const char *utf8, int inv);
void OLED_SetContrast(uint8_t contrast);
void OLED_DisplayOn(int on);
void OLED_DrawProgressBar(int x, int y, int w, int h, int percent);

#endif
