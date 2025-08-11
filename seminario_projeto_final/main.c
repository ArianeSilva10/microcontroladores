#include <stdint.h>
#include "stm32f1xx.h"

#define CE_PIN           0     // PB0
#define CSN_PIN          1    // PB1

// cmd
#define NRF_CMD_READ_REG       0X00
#define NRF_CMD_WRITE_REG      0X20
#define NRF_REG_CONFIG         0X00
#define NRF_REG_STATUS         0X07

void GpioSetup() {
	RCC->APB2ENR |= (1 << 4); //Enable GPIOC Clock
	GPIOC->CRH &= 0xFF0FFFFF; //Set C13 as Output
	GPIOC->CRH |= 0x00200000;
}

void spiSetup(){
	RCC->APB2ENR |= (1<<2);  // clk gpioA
	RCC->APB2ENR |= (1 << 3); //Enable GPIOB Clock
	RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;   // enable alternate function
	RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;    // enable spi1

	// SCK PA5
	GPIOA->CRL &= 0xFFF0FFFF;
	GPIOA->CRL |= 0x000B0000; // 50MHz [21:20] = 11,  [23:22] = 10 -> 1011

	// MOSI PA7 [31:28]
	GPIOA->CRL &= 0x0FFFFFFF;
	GPIOA->CRL |= 0xB0000000;

	// MISO PA6 [27:24]
	GPIOA->CRL &= 0xF0FFFFFF;
	GPIOA->CRL |= 0x04000000; // Floating input [27:26] = 01, [25:24] = 00 -> 0100

	// master
	SPI1->CR1 = 0;  // reset
	SPI1->CR1 |= SPI_CR1_MSTR;   // master mode
	SPI1->CR1 |= SPI_CR1_BR_1 | SPI_CR1_BR_0; // prescaler clk = 72MHz/prescaler 16 (4.5MHz), page 742
	SPI1->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;   //   chip Select, bit 9 e 8
	SPI1->CR1 |= SPI_CR1_SPE;     // enable the spi, bit 6

	// CE (PB0)  chip enable
	GPIOB->CRL &= 0xFFFFFFF0;
	GPIOB->CRL |= 0x0000000B; // 50MHz [1:0] = 11,  [3:2] = 10 -> 1011

	// CSN (PB1)  chip select not
	GPIOB->CRL &= 0xFFFFFF0F;
	GPIOB->CRL |= 0x000000B0; // 50MHz [5:4] = 11,  [7:6] = 10 -> 1011

	// CE = 0 and CSN = 1
	GPIOB->ODR &= ~(1<<CE_PIN);
	GPIOB->ODR |= (1<<CSN_PIN);
}

void nrf_ce_high(){
	GPIOB->ODR |= (1<<CE_PIN);
}

void nrf_ce_low(){
	GPIOB->ODR &= ~(1<<CE_PIN);
}

void nrf_csn_high(){
	GPIOB->ODR |= (1<<CSN_PIN);
}

void nrf_csn_low(){
	GPIOB->ODR &= ~(1<<CSN_PIN);
}

void SPI1_Transmission(uint8_t data){
	while(!(SPI1->SR & SPI_SR_TXE));  // status register & transmit buffer empty, TXE = 1(empty)
	SPI1->DR = data;  // data register, start transmission

	while(!(SPI1->SR & SPI_SR_TXE)); // wait again the buffer empty
	while(SPI1->SR & SPI_SR_BSY);   // BSY = 1, busy transmission, wait finish transmission
}

uint8_t SPI1_Transmit(uint8_t data){
	while(!(SPI1->SR & SPI_SR_TXE));
	SPI1->DR = data;

	while(!(SPI1->SR & SPI_SR_RXNE));  // wait receive data
	return SPI1->DR;   // return data register
}

// read register nrf24l01
uint8_t nrf_read_register(uint8_t reg){
	nrf_csn_low();
	SPI1_Transmit(NRF_CMD_READ_REG | (reg & 0x1f)); // send command to read register
	uint8_t data = SPI1_Transmit(0xff); // send dummy byte to read data
	nrf_csn_high();
	return data;
}

// write register nrf24l01
void nrf_write_register(uint8_t reg, uint8_t data){
	nrf_csn_low();
	SPI1_Transmit(NRF_CMD_WRITE_REG | (reg & 0x1f));
	SPI1_Transmit(data);
	nrf_csn_high();
}

// function to initialize the NRF24L01 in transmitter mode
void nrf_init_transmitter(void) {
	nrf_ce_low();
	nrf_csn_high();

	// reset status register
	nrf_write_register(NRF_REG_CONFIG, 0x0E);    // 0000 0111, bit 1: pwr_up, bit 0: prim_rx = 0 (transmitter mode), bit 3: crc_en = 1 (CRC enabled), bit 2: crco = 0 (2-byte CRC)

	// set RF channel = 2 (2400 + 2 = 2402 MHz)
	nrf_write_register(0x05, 0x02); // RF_CH register

	// set RF setup = 0110 (1Mbps, 0dBm)
	nrf_write_register(0x06, 0x06); // RF_SETUP register

	// set tx address(5 bytes)
	nrf_csn_low();
	SPI1_Transmit(NRF_CMD_WRITE_REG | 0x10); // TX_ADDR
	for (int i = 0; i < 5; i++)
	{
		SPI1_Transmit(0xe7); // example address 0xe7e7e7e7e7

	}
	
	nrf_csn_high();

	// set rx_pw_p0 = 32 // payload width for pipe 0
	nrf_write_register(0x11, 32);

	nrf_ce_high(); // enable the transmitter
}

// function to send data using NRF24L01
void nrf_send_payload(uint8_t *data, uint8_t length) {

	nrf_ce_low(); // disable the transmitter

	// send the command to write payload (w_tx_payload)
	nrf_csn_low();

	SPI1_Transmit(0xA0); // W_TX_PAYLOAD command
	for (uint8_t i = 0; i < length; i++) {
		SPI1_Transmit(data[i]); // send data
	}
	nrf_csn_high();

	nrf_ce_high(); // start transmission
	for (volatile int d = 0; d < 100; d++); // delay for transmission
	nrf_ce_low(); // stop transmission
}

int main(void)
{
	// test with intern led
    spiSetup();
    GpioSetup();
    nrf_init_transmitter();

    uint8_t msg[] = "T:25.4 P:1012";  // payload until 32 bytes

    while (1) {
        nrf_send_payload(msg, sizeof(msg));  // send from radio

        GPIOC->ODR ^= (1 << 13); // led blink on sent

        for (volatile int i = 0; i < 500000; i++);
    }


}
