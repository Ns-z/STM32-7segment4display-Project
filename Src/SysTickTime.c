/*
 * SysTickTime.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "SysTickTime.h"

/*
 * SystemCoreClock normalde system_stm32g0xx.c icinde tanimlidir.
 * O dosya projede varsa onun tanimi kullanilir (bu satir "weak" oldugu icin hata vermez),
 * yoksa bu tanim devreye girer. Reset sonrasi islemci HSI16 ile 16 MHz'de calisir
 * ve biz clock'u degistirmiyoruz.
 */
__attribute__((weak)) uint32_t SystemCoreClock = 16000000U;

static volatile uint32_t millisCounter;

void SysTick_Handler(void) {

	millisCounter++;
}

void TimeInit(void) {

	// 16 MHz / 16000 = 1 kHz -> her 1 ms'de bir interrupt
	SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t MillisGet(void) {

	return millisCounter;
}

void DelayMs(uint32_t delayMilliSecond) {

	uint32_t startMillis = millisCounter;

	// "<=" kullaniyoruz: baslangic bir ms'nin ortasina denk gelse bile en az delayMilliSecond kadar bekler
	while ((millisCounter - startMillis) <= delayMilliSecond) {
		__WFI();
	}
}
