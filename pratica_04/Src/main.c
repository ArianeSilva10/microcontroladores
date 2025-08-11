#include <stdint.h>

#if !defined(__SOFT_FP__) && defined(__ARM_FP)
  #warning "FPU is not initialized, but the project is compiling for an FPU. Please initialize the FPU before use."
#endif

#include "stm32f1xx.h"

#define fCK_PSC 16000000 // Clock do timer TIM2 em Hz
#define prescaler (8000)
//CK_CNT = fCK_PSC / (PSC + 1)

void timer2_set_freq(uint32_t freq_hz) {
    TIM2->CR1 &= ~TIM_CR1_CEN; // Desliga o timer durante a config

    uint32_t CK_CNT = (fCK_PSC / ((prescaler) * freq_hz));

    TIM2->PSC = prescaler - 1;
    TIM2->ARR = CK_CNT - 1;
    TIM2->CNT = 0;

    TIM2->EGR |= TIM_EGR_UG; // Atualiza imediatamente

    TIM2->CR1 |= TIM_CR1_CEN; // Liga o timer
}
/*
 * TIM2interrupt handler
 *
*/

void TIM2_IRQHandler(void){
    static int num_cor = 0;
    static int piscadas = 0;
    static int ligado = 1;

    // Vetor com as combinações das 7 cores (sem preto)
    const uint16_t cores[7] = {
        (1 << 9),                          // Vermelho
        (1 << 8),                          // Verde
        (1 << 7),                          // Azul
        (1 << 9) | (1 << 8),               // Amarelo (R+G)
        (1 << 8) | (1 << 7),               // ciano (G+B)
        (1 << 9) | (1 << 7),               // roxo (R+B)
        (1 << 9) | (1 << 8) | (1 << 7)     // Branco (R+G+B)
    };

    if (TIM2->SR & TIM_SR_UIF) {
        if (ligado) {
        	GPIOB->ODR |= cores[num_cor];
        	ligado = 0;
        } else {
            GPIOB->ODR &= ~((1 << 9) | (1 << 8) | (1 << 7));
            ligado = 1;
            piscadas++;
        }

        if (piscadas == 2) { // 2 piscadas
        	num_cor = (num_cor + 1) % 7; // proxima cor
            piscadas = 0;
        }

        TIM2->SR &= ~TIM_SR_UIF;
    }
}

void TIM2_init(void){
	// Enable clock access to timer2
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

	/* Set UIE(Update interrupt enable) bit
	* in TIMx DMA/Interrupt enable register (TIMx_DIER)
	* to enable timer interrupt*/
	TIM2->DIER |= TIM_DIER_UIE;
	// Enable timer2 interrupt in NVIC
	NVIC_EnableIRQ(TIM2_IRQn);

	// Enable the timer
	TIM2->CR1 |= TIM_CR1_CEN;
}

void setup(void) {
	RCC->APB2ENR |= (1 << 4); //Enable GPIOC Clock
	GPIOC->CRH &= 0xFF0FFFFF; //Set C13 as Output
	GPIOC->CRH |= 0x00200000;


	RCC->APB2ENR |= (1 << 3); //Enable GPIOB Clock
	GPIOB->CRH &= 0xFFFFFF0F; //Set B9 as Output
	GPIOB->CRH |= 0x00000020;

	GPIOB->CRH &= 0xFFFFFFF0; //Set B8 as Output
	GPIOB->CRH |= 0x00000002; // 0001 0000 0000

	GPIOB->CRL &= 0x0FFFFFFF; //Set B7 as Output
	GPIOB->CRL |= 0x20000000; // 1000 0000

	GPIOB->ODR &= ~((1 << 7) | (1 << 8) | (1 << 9));

	GPIOB->CRL &= 0xF0FFFFFF; //Set B6 as Input [27:24]
	GPIOB->CRL |= 0x08000000; // 1000 0000 [27:26]
	GPIOB->ODR &= ~0x00000040; // pull down  0100 0000

	AFIO->EXTICR[1] |= AFIO_EXTICR2_EXTI6_PB; // Tie PB6 to EXTI1
	EXTI->FTSR |= (1<<6);   // Enable falling edge trigger on EXTI0 0001

	EXTI->IMR  |= (1 << 6);  // mask EXTI4
	EXTI->RTSR |= (1 << 6);
	EXTI->FTSR |= (1 << 6);  // falling edge
	// Enable EXTI1 interrupt on NVIC
	NVIC_EnableIRQ(EXTI9_5_IRQn);
	NVIC_SetPriority(EXTI9_5_IRQn,0x20); // Priority level 2
	__enable_irq();

}

void EXTI9_5_IRQHandler(void) {
    static uint8_t estado = 0;

    if (EXTI->PR & (1 << 6)) {
        estado = (estado + 1) % 3;

        switch (estado) {
            case 0:
				timer2_set_freq(2);
				break;
            case 1:
				timer2_set_freq(3);
				break;
            case 2:
				timer2_set_freq(4);
				break;
        }

        EXTI->PR = (1 << 6); // limpa flag
    }
}
int main(void){
	setup();
	TIM2_init();
	timer2_set_freq(1);
	while(1);
}
