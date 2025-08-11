#include "stm32f1xx.h"

void pisca_Led(void){
	while (1) {
		GPIOC->ODR ^= (1 << 13); // alterna LED PC13
	    for (volatile int i = 0; i < 50000; i++);
	}
}
void setup() {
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

	// buttons
	GPIOB->CRL &= 0xF0FFFFFF; //Set B6 as Input [27:24]
	GPIOB->CRL |= 0x08000000; // 1000 0000 [27:26]
	GPIOB->ODR &= ~0x00000040; // pull down  0100 0000

	GPIOB->CRL &= 0xFF0FFFFF; //Set B5 as Input [23:20]
	GPIOB->CRL |= 0x00800000; // 1000 0000 0000 0000 0000 0000
	GPIOB->ODR &= ~0x00000020; // pull down  0010 0000

	GPIOB->CRL &= 0xFFF0FFFF; //Set B4 as Input
	GPIOB->CRL |= 0x00080000; // 1000 0000 0000 0000 0000 [19:18]
	GPIOB->ODR &= ~0x00000010; // pull down  0001 0000


    // Habilita interrupção no NVIC (EXTI9_5 cobre EXTI5 até EXTI9)
    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
}

void AFIO_config(void){
	   // Mapeia EXTIx para PBx - 0001: PB[x] pin - 9.4.4 pag 191
	   AFIO->EXTICR[1] &= ~(0xF << 8);   // limpa EXTICR2[11:8]
	   AFIO->EXTICR[1] |=  (0x1 << 8);   // seleciona PORTB para EXTI6

	   AFIO->EXTICR[1] &= ~(0xF << 4);   // limpa EXTICR2[7:4]
	   AFIO->EXTICR[1] |=  (0x1 << 4);   // seleciona PORTB para EXTI5

	   AFIO->EXTICR[1] &= ~(0xF << 0);   // limpa EXTICR2[3:0]
	   AFIO->EXTICR[1] |=  (0x1 << 0);   // seleciona PORTB para EXTI4
}


void EXTI_config(void){
    // Configura EXTI6, EXTI7 e EXTI8 para interrupção por borda de subida e descida
	for(int i=4; i<7; i++){  // *MODIFICADO : botões nos pinos 4,5,6 vamos usar essas linhas
		EXTI->IMR  |= (1 << i);  // mask EXTI6, EXTI7 e EXTI8
		EXTI->RTSR |= (1 << i);  // rising edge
		//EXTI->FTSR |= (1 << i);  // falling edge  *MODIFICADO, está em pull down, logo borda de subida
	}
}

// Interrupção para EXTI6 (PB6)
void EXTI9_5_IRQHandler(void) {
	if(EXTI->PR & (1 << 6)) { // Verifica se EXTI6 causou a interrupção
        if (GPIOB->IDR & (1 << 6)) {
            GPIOB->ODR |= (1 << 9);
        } else {
            GPIOB->ODR &= ~(1 << 9);
        }

        EXTI->PR |= (1 << 6); // limpa flag
    }

    if(EXTI->PR & (1 << 5)){
    	if(GPIOB->IDR & (1 << 5)){
    		GPIOB->ODR |= (1 << 8);
    	} else {
    		GPIOB->ODR &= ~(1 << 8);
    	}
    	EXTI->PR |= (1 << 6); //
    }
}

void EXTI4_IRQHandler(void) {
    if (EXTI->PR & (1 << 4)) {
        if (GPIOB->IDR & (1 << 4)) {
            GPIOB->ODR |= (1 << 7);
        } else {
            GPIOB->ODR &= ~(1 << 7);
        }
        EXTI->PR |= (1 << 4); // limpa flag
    }
}

int main(void) {
    setup();
    AFIO_config();
    EXTI_config();
    pisca_Led(); // * MODIFICADO : chamei essa função só pra ver se o código tava rodando
}
