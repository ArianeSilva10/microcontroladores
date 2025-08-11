/**
- Francisca Ariane dos Santos da Silva
- Raissa Ivyna Moreira de Oliveira
- Beatriz Leite Damascena
 */

#include <stdint.h>
#include "stm32f1xx.h"

volatile uint32_t duty_r = 0;
volatile uint32_t duty_g = 0;
volatile uint32_t duty_b = 0;
volatile int8_t current_step = 5;   // velocity fade
volatile uint8_t current_color = 0;   // red = 0, green = 1, blue = 2
volatile uint8_t fade_direction = 1;   //

void GpioSetup(){

	// Set Bit 4 to enable GPIOC clock
	RCC->APB2ENR |= (1 << 4);

	// Make GPIOE Pin13 output
	GPIOC->CRH &= 0xFF0FFFFF;
	GPIOC->CRH |= 0x00200000;


	RCC->APB2ENR |= (1 << 3); //Enable GPIOB Clock

	GPIOB->CRH &= 0xFFFFFF00; // Set B8 and B9 as Output
	GPIOB->CRH |= 0x000000BB;

	GPIOB->CRL &= 0x0FFFFFFF; //Set B7 as Output
	GPIOB->CRL |= 0xB0000000;  // b = 1011, [15:14] = 10, [13:12] = 11

	// note led RGB : b7 -> red, b8-> green, b9 -> blue
}

void PWM_setup(){
	/*Configure AF*/

	// Set Bit 2 to enable AF clock
	RCC->APB1ENR |= (1 << 2);

	TIM4->PSC = 0;
	TIM4->ARR = 100;

	TIM4->CCMR1 |= (6 << 12); // [14:12]
	TIM4->CCMR2 |= (6 << 4) | (6 << 12);

	TIM4->CCER  |= TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E;  // enable outputs

	TIM4->CCR2 = duty_r;
	TIM4->CCR3 = duty_g;
	TIM4->CCR4 = duty_b;

	TIM4->CR1   |= TIM_CR1_CEN;    // push on timer

}

void TIM3_IRQHandler(){
	if(TIM3->SR & TIM_SR_UIF){
		TIM3->SR &= ~TIM_SR_UIF;   // clear update flag

		switch(current_color){
		case 0:
			if(fade_direction){
				duty_r += current_step;
				if(duty_r >= 100){
					duty_r = 100;
					fade_direction = 0;
				}
			} else {
				duty_r -= current_step;
				if(duty_r <= 0){
					duty_r = 0;
					fade_direction = 1;
					current_color = 1;  // next color
				}
			}
			break;
		case 1:
			if(fade_direction){
				duty_g += current_step;
				if(duty_g >= 100){
					duty_g = 100;
					fade_direction = 0;
				}
			} else {
				duty_g -= current_step;
				if(duty_g <= 0){
					duty_g = 0;
					fade_direction = 1;
					current_color = 2;  // next color
				}
			}
			break;
		case 2:  // blue
			if(fade_direction){
				duty_b += current_step;
				if(duty_b >= 100){
					duty_b = 100;
					fade_direction = 0;
				}
			} else {
				duty_b -= current_step;
				if(duty_b <= 0){
					duty_b = 0;
					fade_direction = 1;
					current_color = 3;  // next color
				}
			}
			break;

		case 3:  // yellow
			if(fade_direction){
				duty_r += current_step;
				duty_g += current_step;
				if(duty_r >= 100 && duty_g >= 100){
					duty_r = 100;
					duty_g = 100;
					fade_direction = 0;
				}
			} else {
				duty_r -= current_step;
				duty_g -= current_step;
				if(duty_r <= 0 && duty_g <= 0){
					duty_g = 0;
					duty_r = 0;
					fade_direction = 1;
					current_color = 4;  // next color
				}
			}
			break;

		case 4:     // ciano
			if(fade_direction){
				duty_g += current_step;
				duty_b += current_step;
				if(duty_g >= 100 && duty_b >= 100){
					duty_g = 100;
					duty_b = 100;
					fade_direction = 0;
				}
			} else {
				duty_g -= current_step;
				duty_b -= current_step;
				if(duty_g <= 0 && duty_b <= 0){
					duty_b = 0;
					duty_g = 0;
					fade_direction = 1;
					current_color = 5;  // next color
				}
			}
			break;

		case 5:     // magenta
			if(fade_direction){
				duty_r += current_step;
				duty_b += current_step;
				if(duty_r >= 100 && duty_b >= 100){
					duty_r = 100;
					duty_b = 100;
					fade_direction = 0;
				}
			} else {
				duty_r -= current_step;
				duty_b -= current_step;
				if(duty_r <= 0 && duty_b <= 0){
					duty_b = 0;
					duty_r = 0;
					fade_direction = 1;
					current_color = 6;  // next color
				}
			}
			break;

		case 6:     // branco
			if(fade_direction){
				duty_g += current_step;
				duty_b += current_step;
				duty_r += current_step;
				if(duty_g >= 100 && duty_b >= 100 &&  duty_r >= 100){
					duty_g = 100;
					duty_b = 100;
					duty_r = 100;
					fade_direction = 0;
				}
			} else {
				duty_g -= current_step;
				duty_b -= current_step;
				duty_r -= current_step;
				if(duty_g <= 0 && duty_b <= 0 && duty_r <= 0){
					duty_b = 0;
					duty_g = 0;
					duty_r = 0;
					fade_direction = 1;
					current_color = 0;  // next color
				}
			}
			break;
		}

	TIM4->CCR2 = duty_r;
	TIM4->CCR3 = duty_g;
	TIM4->CCR4 = duty_b;
	}
}

void Timer3_InterruptionSetup(){
	/*Configure timer3*/

	// Enable clock access to timer2
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

	TIM3->PSC = 7200 - 1;   // 10kHz/7200 = 1.38kHz
	TIM3->ARR = 250 - 1;   // periodo = ( 249) / 1.38 kHz = 180ms
	TIM3->DIER |= TIM_DIER_UIE;      // enable interrupt for update
	NVIC_EnableIRQ(TIM3_IRQn);   // enable interrupt on the NVIC
	TIM3->CR1   |= TIM_CR1_CEN;    // push on timer
}

int main(void)
{
	GpioSetup();
	PWM_setup();
	Timer3_InterruptionSetup();


	while(1);

}
