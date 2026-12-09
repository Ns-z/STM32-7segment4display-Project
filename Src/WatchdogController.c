/*
 * WatchdogController.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "WatchdogController.h"

#define IWDG_KEY_RELOAD 0xAAAAU
#define IWDG_KEY_ENABLE 0xCCCCU
#define IWDG_KEY_ACCESS 0x5555U

int WatchdogResetCheck(void) {

	// reset sebebi IWDG ise flag set olur
	int resetByWatchdog = ((RCC->CSR & RCC_CSR_IWDGRSTF) != 0U) ? 1 : 0;

	// reset flag'lerini temizle (sonraki reset'te eski bilgi kalmasin)
	RCC->CSR |= RCC_CSR_RMVF;

	return resetByWatchdog;
}

void WatchdogInit(void) {

	// debugger breakpoint'te dururken watchdog reset atmasin
	RCC->APBENR1 |= RCC_APBENR1_DBGEN;
	DBG->APBFZ1 |= DBG_APB_FZ1_DBG_IWDG_STOP;

	IWDG->KR = IWDG_KEY_ENABLE; // watchdog'u baslat (bundan sonra durdurulamaz, LSI kendiliginden acilir)
	IWDG->KR = IWDG_KEY_ACCESS; // PR ve RLR yazma kilidini ac
	IWDG->PR = 4U;              // prescaler /64 -> yaklasik 500 Hz
	IWDG->RLR = 1000U - 1U;     // yaklasik 2 saniye

	while (IWDG->SR != 0U) {
		// degerler LSI clock domain'ine aktarilana kadar bekle
	}

	IWDG->KR = IWDG_KEY_RELOAD; // sayaci yenile
}

void WatchdogKick(void) {

	IWDG->KR = IWDG_KEY_RELOAD;
}
