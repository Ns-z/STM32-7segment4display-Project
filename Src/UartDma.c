/*
 * UartDma.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "UartDma.h"

#define UART_BAUDRATE 115200U
#define DMAMUX_REQUEST_USART2_TX 53

#define UART_TX_PIN_NUMBER 2 // PA2 CONNECTED (ST-LINK sanal COM portu)

static volatile int uartDmaBusy = 0;

// DMA gonderimi bitince (veya hata olursa) buraya gelir
void DMA1_Channel2_3_IRQHandler(void) {

	if (DMA1->ISR & (DMA_ISR_TCIF2 | DMA_ISR_TEIF2)) {

		DMA1->IFCR = DMA_IFCR_CTCIF2 | DMA_IFCR_CTEIF2;

		// kanali kapat, buffer artik tekrar kullanilabilir
		DMA1_Channel2->CCR &= ~DMA_CCR_EN;
		uartDmaBusy = 0;
	}
}

void UartDmaInit(void) {

	/* Enable GPIOA, DMA1 and USART2 clock */
	RCC->IOPENR |= (1U << 0);
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;
	RCC->APBENR1 |= RCC_APBENR1_USART2EN;

	// SETUP PA2 AS alternate function (MODER = 10), AF1 = USART2_TX
	GPIOA->MODER &= ~(3U << 2 * UART_TX_PIN_NUMBER);
	GPIOA->MODER |= (2U << 2 * UART_TX_PIN_NUMBER);
	GPIOA->AFR[0] &= ~(0xFU << 4 * UART_TX_PIN_NUMBER);
	GPIOA->AFR[0] |= (1U << 4 * UART_TX_PIN_NUMBER);

	// baudrate (yuvarlayarak bol)
	USART2->BRR = (SystemCoreClock + (UART_BAUDRATE / 2U)) / UART_BAUDRATE;

	// TX istegini DMA'ya yonlendir, transmitter ve USART'i ac
	USART2->CR3 = USART_CR3_DMAT;
	USART2->CR1 = USART_CR1_TE | USART_CR1_UE;

	// DMAMUX kanal 1 = DMA1 kanal 2 (numara 1 kayik)
	DMAMUX1_Channel1->CCR = DMAMUX_REQUEST_USART2_TX;
	DMA1_Channel2->CPAR = (uint32_t) &USART2->TDR;

	// memory -> peripheral (DIR), memory increment, transfer complete ve transfer error interrupt
	DMA1_Channel2->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE | DMA_CCR_TEIE;

	NVIC_SetPriority(DMA1_Channel2_3_IRQn, 3);
	NVIC_EnableIRQ(DMA1_Channel2_3_IRQn);
}

/*
 * ONEMLI: DMA gonderim bitene kadar data'ya erisir, buffer o zamana kadar yasamali.
 * Bu yuzden cagiran taraf static veya global buffer vermeli (yerel degisken olmaz).
 */
int UartDmaSend(const char *data, uint16_t length) {

	if (uartDmaBusy != 0 || length == 0U) {
		return 0;
	}

	uartDmaBusy = 1;

	DMA1_Channel2->CCR &= ~DMA_CCR_EN;
	DMA1->IFCR = DMA_IFCR_CGIF2;
	DMA1_Channel2->CMAR = (uint32_t) data;
	DMA1_Channel2->CNDTR = length;
	DMA1_Channel2->CCR |= DMA_CCR_EN;

	return 1;
}

int UartDmaBusyCheck(void) {

	return uartDmaBusy;
}
