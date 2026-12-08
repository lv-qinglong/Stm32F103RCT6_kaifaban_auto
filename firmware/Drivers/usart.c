#include "usart.h"
#include "board_config.h"
#include "gpio_util.h"
#include <stdarg.h>
#include <stdio.h>

void USART_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    /* PA9 AF PP TX, PA10 input floating RX */
    GPIO_ConfigPin(GPIOA, 9, GPIO_MODE_AF_PP_50MHZ);
    GPIO_ConfigPin(GPIOA, 10, GPIO_MODE_IN_FLOATING);

    USART1->CR1 = 0;
    USART1->BRR = (SystemCoreClock + USART_BAUD / 2U) / USART_BAUD;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void USART_WriteChar(char c)
{
    while ((USART1->SR & USART_SR_TXE) == 0) {
    }
    USART1->DR = (uint16_t)c;
}

void USART_Write(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            USART_WriteChar('\r');
        }
        USART_WriteChar(*s++);
    }
}

void USART_Printf(const char *fmt, ...)
{
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    USART_Write(buf);
}
