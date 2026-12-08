#ifndef USART_H
#define USART_H

#include <stdint.h>

void USART_Init(void);
void USART_WriteChar(char c);
void USART_Write(const char *s);
void USART_Printf(const char *fmt, ...);

#endif
