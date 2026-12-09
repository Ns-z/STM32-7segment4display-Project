/*
 * UartDma.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef UARTDMA_H_
#define UARTDMA_H_

#include <stdint.h>

/*
 * USART2 TX = PA2 (AF1), 115200 8N1
 * Gonderimi DMA1 kanal 2 yapar (DMAMUX request 53), CPU sadece baslatir.
 */
void UartDmaInit(void);
int UartDmaSend(const char *data, uint16_t length); // onceki gonderim bitmediyse 0 doner
int UartDmaBusyCheck(void);

#endif /* UARTDMA_H_ */
