#include "delay.h"
#include "board_config.h"

static volatile uint32_t g_tick_ms = 0;

void Delay_Init(void)
{
    SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE | SysTick_CTRL_TICKINT | SysTick_CTRL_ENABLE;
}

void SysTick_Handler(void)
{
    g_tick_ms++;
}

uint32_t millis(void)
{
    return g_tick_ms;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = g_tick_ms;
    while ((g_tick_ms - start) < ms) {
    }
}

void Delay_us(uint32_t us)
{
    /* Busy wait based on SystemCoreClock. Adequate for DHT11 bit timing. */
    uint32_t cycles = (SystemCoreClock / 1000000UL) * us;
    cycles /= 4U; /* rough loop cost compensation */
    while (cycles--) {
        __asm volatile("nop");
    }
}
