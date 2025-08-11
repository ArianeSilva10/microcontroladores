#include "stm32f1xx.h"

void I2C1_Init(void) {
    // Habilita clock do GPIOB e I2C1
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    // Configura PB6 (SCL) e PB7 (SDA) como Alternate Function Open-Drain
    GPIOB->CRL &= ~((0xF << (6 * 4)) | (0xF << (7 * 4))); // limpa bits
    GPIOB->CRL |=  ((0xB << (6 * 4)) | (0xB << (7 * 4))); // 0xB = AF Open-Drain, 50 MHz

    // Reset do I2C1
    I2C1->CR1 |= I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    // Configura clock I2C (assumindo APB1 = 36 MHz)
    I2C1->CR2 = 36;         // Frequência do periférico em MHz
    I2C1->CCR = 180;        // 36 MHz / (2 * 180) = 100 kHz
    I2C1->TRISE = 37;       // Máx subida = 1000 ns → (1000ns / 27.7ns) + 1 = ~37

    // Habilita o I2C
    I2C1->CR1 |= I2C_CR1_PE;
}

void I2C1_Write(uint8_t addr, uint8_t *data, uint8_t len) {
    // Gera START
    I2C1->CR1 |= I2C_CR1_START;
    while (!(I2C1->SR1 & I2C_SR1_SB));

    // Envia endereço com bit de escrita (0)
    I2C1->DR = addr << 1;
    while (!(I2C1->SR1 & I2C_SR1_ADDR));
    (void)I2C1->SR2; // Leitura dummy para limpar ADDR

    // Envia os bytes
    for (uint8_t i = 0; i < len; i++) {
        while (!(I2C1->SR1 & I2C_SR1_TXE));
        I2C1->DR = data[i];
    }

    // Espera fim da transmissão
    while (!(I2C1->SR1 & I2C_SR1_BTF));

    // Gera STOP
    I2C1->CR1 |= I2C_CR1_STOP;
}

int main(void) {
    I2C1_Init();

    uint8_t init_cmd[3] = {0xBE, 0x08, 0x00};
    I2C1_Write(0x38, init_cmd, 3);

    while (1) {
        // loop principal
    }
}

