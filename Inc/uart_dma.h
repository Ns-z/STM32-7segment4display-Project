#ifndef UART_DMA_H
#define UART_DMA_H
#include <stdint.h>
#include <stdbool.h>

/* USART2 TX on PA2 (AF1), 115200 8N1. Transmission is done by DMA1 channel 2 (DMAMUX request 53);
 * the CPU only starts a transfer, the transfer-complete IRQ releases the buffer. */

void Uart_Init(void);
bool Uart_SendDma(const char *data, uint16_t len);  /* false if previous transfer still running */
bool Uart_IsBusy(void);

#endif
