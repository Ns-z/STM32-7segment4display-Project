/*
 * ButtonController.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "ButtonController.h"
#include "SysTickTime.h"

#define BUTTON_PIN_NUMBER 0 // PB0 CONNECTED
#define BUTTON_DEBOUNCE_MS 50U

static volatile int buttonPressedFlag = 0;
static volatile uint32_t buttonLastPressMillis = 0;

void EXTI0_1_IRQHandler(void) {

	// G0'da falling ve rising pending flag'leri ayri, temizlemek icin 1 yazilir
	if (EXTI->FPR1 & EXTI_FPR1_FPIF0) {

		EXTI->FPR1 = EXTI_FPR1_FPIF0;

		// debounce: son kabul edilen basistan 50 ms gecmediyse yok say
		uint32_t nowMillis = MillisGet();

		if ((nowMillis - buttonLastPressMillis) >= BUTTON_DEBOUNCE_MS) {
			buttonLastPressMillis = nowMillis;
			buttonPressedFlag = 1;
		}
	}
}

void ButtonInit(void) {

	/* Enable GPIOB clock */
	RCC->IOPENR |= (1U << 1);

	// SETUP PB0 AS input
	GPIOB->MODER &= ~(3U << 2 * BUTTON_PIN_NUMBER);

	// internal pull-up (PUPDR = 01), basilmayinca HIGH, basinca GND'ye cekilir
	GPIOB->PUPDR &= ~(3U << 2 * BUTTON_PIN_NUMBER);
	GPIOB->PUPDR |= (1U << 2 * BUTTON_PIN_NUMBER);

	// EXTI hat 0'i port B'ye bagla (port B = 1)
	EXTI->EXTICR[0] &= ~EXTI_EXTICR1_EXTI0_Msk;
	EXTI->EXTICR[0] |= (1U << EXTI_EXTICR1_EXTI0_Pos);

	// falling edge'de interrupt uret, mask'i ac
	EXTI->FTSR1 |= EXTI_FTSR1_FT0;
	EXTI->IMR1 |= EXTI_IMR1_IM0;

	NVIC_SetPriority(EXTI0_1_IRQn, 2);
	NVIC_EnableIRQ(EXTI0_1_IRQn);
}

int ButtonPressedCheck(void) {

	if (buttonPressedFlag != 0) {
		buttonPressedFlag = 0;
		return 1;
	}

	return 0;
}
