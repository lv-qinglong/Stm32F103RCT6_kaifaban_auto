#include "board_config.h"

uint32_t SystemCoreClock = SYSTEM_CLOCK_HZ;

static void SystemClock_Config(void)
{
    /* Enable HSE */
    RCC->CR |= RCC_CR_HSEON;
    for (volatile uint32_t i = 0; i < 500000; i++) {
        if (RCC->CR & RCC_CR_HSERDY) {
            break;
        }
    }

    if (RCC->CR & RCC_CR_HSERDY) {
        FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
        /* HCLK=72MHz, PCLK2=72MHz, PCLK1=36MHz, PLL = HSE * 9 */
        RCC->CFGR = RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9 |
                    RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE2_DIV1;
        RCC->CR |= RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) == 0) {
        }
        RCC->CFGR = (RCC->CFGR & ~0x3U) | RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & 0xCU) != RCC_CFGR_SWS_PLL) {
        }
        SystemCoreClock = 72000000UL;
    } else {
        /* Fallback HSI 8MHz */
        SystemCoreClock = 8000000UL;
    }
}

void SystemInit(void)
{
    /* Reset clock config bits carefully */
    RCC->CR |= RCC_CR_HSION;
    RCC->CFGR &= 0xF8FF0000U;
    RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_CSSON | RCC_CR_PLLON);
    RCC->CR &= ~RCC_CR_HSEBYP;
    RCC->CFGR &= 0xFF80FFFFU;
    RCC->CIR = 0;
    SystemClock_Config();
}
