#ifndef GPIO_UTIL_H
#define GPIO_UTIL_H

#include "stm32f103xb.h"

void GPIO_EnableClocks(void);
void GPIO_ConfigPin(GPIO_TypeDef *port, uint32_t pin, uint32_t mode);
void GPIO_WritePin(GPIO_TypeDef *port, uint32_t pin, int level);
int GPIO_ReadPin(GPIO_TypeDef *port, uint32_t pin);
void GPIO_TogglePin(GPIO_TypeDef *port, uint32_t pin);

#endif
