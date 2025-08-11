#include "stm32f1xx.h"
/*
   Francisca Ariane dos Santos da Silva
   Raissa Ivyna Moreira de Oliveira
   Beatriz Leite Damascena
 */
void delay_ms(uint32_t ms) {
    SysTick->LOAD = 8000 - 1;
    SysTick->VAL = 0;
    SysTick->CTRL = 5;
    for (uint32_t i = 0; i < ms; i++) {
        while (!(SysTick->CTRL & (1 << 16)));
    }
    SysTick->CTRL = 0;
}

void ADC1_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_ADC1EN;

    // PA0, PA1, PA2 como entrada analogica (LDR1, LDR2, Pot)
    GPIOA->CRL &= ~(0xF << (0 * 4)); // PA0
    GPIOA->CRL &= ~(0xF << (1 * 4)); // PA1
    GPIOA->CRL &= ~(0xF << (2 * 4)); // PA2

    ADC1->CR2 |= ADC_CR2_ADON;
    for (volatile int i = 0; i < 1000; i++);
    ADC1->CR2 |= ADC_CR2_ADON;
    ADC1->CR2 |= ADC_CR2_CAL;
    while (ADC1->CR2 & ADC_CR2_CAL);
}

uint16_t ADC1_read(uint8_t channel) {
    ADC1->SQR3 = channel;               // Seleciona canal ADCx_INy
    ADC1->CR2 |= ADC_CR2_ADON;          // Inicia conversão
    while (!(ADC1->SR & ADC_SR_EOC));   // Espera término
    return ADC1->DR;
}

void PWM_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;  // Habilita clock do TIM1


    // PA6 -> TIM3_CH1 (azul)
    GPIOA->CRL &= ~(0xF << (6 * 4));
    GPIOA->CRL |=  (0xB << (6 * 4));

    GPIOA->CRH &= ~(0xF << (0 * 4));     // Zera bits de PA8
    GPIOA->CRH |=  (0xB << (0 * 4));     // PA8 (TIM1_CH1) como AF Push-pull 50MHz

    // PB1 -> TIM3_CH4 (verde)
    GPIOB->CRL &= ~(0xF << (1 * 4));
    GPIOB->CRL |=  (0xB << (1 * 4));

    TIM1->PSC = 72 - 1;       // Prescaler: 72 MHz / 72 = 1 MHz
    TIM1->ARR = 1000 - 1;     // PWM freq = 1 kHz

    TIM1->CCMR1 |= (6 << 4);  // PWM1 mode no CH1
    TIM1->CCER  |= TIM_CCER_CC1E; // Habilita saída CH1
    TIM1->BDTR  |= TIM_BDTR_MOE;  // Habilita driver principal
    TIM1->CR1   |= TIM_CR1_CEN;   // Liga o timer

    TIM3->PSC = 72 - 1;       // 1 MHz
    TIM3->ARR = 1000 - 1;     // 1 ms → 1 kHz

    TIM3->CCMR1 |= (6 << 4);  // CH1 PWM1
    TIM3->CCMR2 |= (6 << 4) | (6 << 12); // CH3, CH4 PWM1

    TIM3->CCER |= TIM_CCER_CC1E | TIM_CCER_CC3E | TIM_CCER_CC4E;

    TIM3->CR1 |= TIM_CR1_CEN;
}

void set_RGB(uint16_t red, uint16_t green, uint16_t blue) {
    uint16_t r = (red * 1000) / 4095;
    uint16_t g = (green * 1000) / 4095;
    uint16_t b = (blue * 1000) / 4095;

    TIM1->CCR1 = r; // Vermelho em PA8
    //TIM3->CCR3 = r; // Vermelho
    TIM3->CCR4 = g; // Verde
    TIM3->CCR1 = b; // Azul
}

int main(void) {
    ADC1_init();
    PWM_init();

    while (1) {
        uint16_t potR = ADC1_read(0); // PA0
        uint16_t potG = ADC1_read(1); // PA1
        uint16_t potB  = ADC1_read(2); // PA2

        set_RGB(potR, potG, potB);
        delay_ms(100);
    }
}
