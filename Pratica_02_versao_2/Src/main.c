#include "stm32f1xx.h"

void SystemClock_Config(void) {
    // Habilita HSE
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    // Configura PLL: HSE como fonte, multiplicador x9
    RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // Seleciona PLL como clock do sistema
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}



void GPIO_Config(void) {
    // Habilita clocks: GPIOA, GPIOB, GPIOC e AFIO
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN | RCC_APB2ENR_AFIOEN;

    // LED PC13 - Output push-pull 2MHz
    GPIOC->CRH &= ~(0xF << 20);
    GPIOC->CRH |= (0x2 << 20);

    // LEDs PB7, PB8, PB9 - Output push-pull 2MHz
    GPIOB->CRL &= ~(0xF << 28); GPIOB->CRL |= (0x2 << 28); // PB7
    GPIOB->CRH &= ~(0xF << 0);  GPIOB->CRH |= (0x2 << 0);  // PB8
    GPIOB->CRH &= ~(0xF << 4);  GPIOB->CRH |= (0x2 << 4);  // PB9

    // Botões PB4, PB5, PB6 - Input with pull-up
    GPIOB->CRL &= ~(0xF << 16); GPIOB->CRL |= (0x8 << 16); // PB4
    GPIOB->CRL &= ~(0xF << 20); GPIOB->CRL |= (0x8 << 20); // PB5
    GPIOB->CRL &= ~(0xF << 24); GPIOB->CRL |= (0x8 << 24); // PB6

    // Ativa pull-ups nos botões
    GPIOB->ODR |= (1 << 4) | (1 << 5) | (1 << 6);
}

void AFIO_Config(void) {
    // Configura EXTI4, EXTI5, EXTI6 para usar GPIOB
    AFIO->EXTICR[1] &= ~(0xF << 0); AFIO->EXTICR[1] |= (0x1 << 0); // EXTI4 -> PB4
    AFIO->EXTICR[1] &= ~(0xF << 4); AFIO->EXTICR[1] |= (0x1 << 4); // EXTI5 -> PB5
    AFIO->EXTICR[1] &= ~(0xF << 8); AFIO->EXTICR[1] |= (0x1 << 8); // EXTI6 -> PB6
}

void EXTI_Config(void) {
    // Configura para detectar borda de descida (botão pressionado)
    EXTI->FTSR |= (1 << 4) | (1 << 5) | (1 << 6);

    // Habilita interrupções
    EXTI->IMR |= (1 << 4) | (1 << 5) | (1 << 6);

    // Configura prioridades do NVIC
    NVIC_SetPriority(EXTI4_IRQn, 1);
    NVIC_SetPriority(EXTI9_5_IRQn, 2);

    // Habilita interrupções no NVIC
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void EXTI4_IRQHandler(void) {
    if (EXTI->PR & (1 << 4)) {
        // Toggle LED PB7
        GPIOB->ODR ^= (1 << 7);
        // Limpa flag de interrupção
        EXTI->PR |= (1 << 4);
    }
}

void EXTI9_5_IRQHandler(void) {
    if (EXTI->PR & (1 << 5)) {
        // Toggle LED PB8
        GPIOB->ODR ^= (1 << 8);
        // Limpa flag de interrupção
        EXTI->PR |= (1 << 5);
    }
    if (EXTI->PR & (1 << 6)) {
        // Toggle LED PB9
        GPIOB->ODR ^= (1 << 9);
        // Limpa flag de interrupção
        EXTI->PR |= (1 << 6);
    }
}

int main(void) {
    SystemClock_Config();
    GPIO_Config();
    AFIO_Config();
    EXTI_Config();

    while (1) {
        // Loop principal
    }
}
