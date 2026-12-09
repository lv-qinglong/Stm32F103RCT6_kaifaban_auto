#include "gpio_util.h"

void GPIO_EnableClocks(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN |
                    RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_IOPDEN;
    /* Free PB3/PB4/PA15 from JTAG, keep SWD */
    AFIO->MAPR = (AFIO->MAPR & ~(0x7U << 24)) | (0x2U << 24);
}

void GPIO_ConfigPin(GPIO_TypeDef *port, uint32_t pin, uint32_t mode)
{
    volatile uint32_t *cr = (pin < 8U) ? &port->CRL : &port->CRH;
    uint32_t shift = (pin < 8U) ? (pin * 4U) : ((pin - 8U) * 4U);
    uint32_t tmp = *cr;
    tmp &= ~(0xFU << shift);
    tmp |= (mode & 0xFU) << shift;
    *cr = tmp;
}

void GPIO_WritePin(GPIO_TypeDef *port, uint32_t pin, int level)
{
    if (level) {
        port->BSRR = (1U << pin);
    } else {
        port->BSRR = (1U << (pin + 16U));
    }
}

int GPIO_ReadPin(GPIO_TypeDef *port, uint32_t pin)
{
    return (port->IDR & (1U << pin)) ? 1 : 0;
}

void GPIO_TogglePin(GPIO_TypeDef *port, uint32_t pin)
{
    port->ODR ^= (1U << pin);
}
