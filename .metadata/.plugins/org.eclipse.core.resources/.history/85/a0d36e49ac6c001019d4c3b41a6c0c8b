#include "stm32f1xx.h"

volatile uint8_t flag = 0;

void SysTick_Handler(void)
{
    flag = 1;
}

int main(void)
{
    RCC->APB2ENR |= (1 << 4);

    GPIOC->CRH &= 0xFF0FFFFF;
    GPIOC->CRH |= 0x00200000;

    SysTick_Config(SystemCoreClock / 2);

    while (1)
    {
        __WFI();

        if (flag)
        {
            flag = 0;
            GPIOC->ODR ^= (1 << 13);
        }
    }
}
