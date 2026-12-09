/*
 * SegmentController.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "SegmentDigitController.h"

// PB1-PB8 SEGMENT connections
// segmentler ACTIVE LOW: pin LOW = segment yanar, pin HIGH = segment soner
#define SEGMENT_A_PIN_NUMBER 1 //PB1 CONNECTED
#define SEGMENT_B_PIN_NUMBER 2 //PB2 CONNECTED
#define SEGMENT_C_PIN_NUMBER 3 //PB3 CONNECTED
#define SEGMENT_D_PIN_NUMBER 4 //PB4 CONNECTED
#define SEGMENT_E_PIN_NUMBER 5 //PB5 CONNECTED
#define SEGMENT_F_PIN_NUMBER 6 //PB6 CONNECTED
#define SEGMENT_G_PIN_NUMBER 7 //PB7 CONNECTED
#define SEGMENT_DOT_PIN_NUMBER 8 //PB8 CONNECTED

// PB1..PB8 pinlerinin hepsi bir arada (BSRR yazarken kullanilir)
#define SEGMENT_ALL_PIN_MASK (0xFFU << SEGMENT_A_PIN_NUMBER)

// digitler ACTIVE HIGH: pin HIGH = digit secili
#define DIGIT_1 0 // PA0 CONNECTED digit en sagdaki en kucuk
#define DIGIT_2 1 // PA1 CONNECTED
#define DIGIT_3 4 // PA4 CONNECTED
#define DIGIT_4 5 // PA5 CONNECTED digit en soldaki en buyuk

#define DIGIT_ALL_PIN_MASK ((1U << DIGIT_1) | (1U << DIGIT_2) | (1U << DIGIT_3) | (1U << DIGIT_4))

// digitIndex 0 = en sagdaki digit
static const int digitPinNumber[DIGIT_COUNT] = { DIGIT_1, DIGIT_2, DIGIT_3, DIGIT_4 };

/*
 * GPIO clock'lari bir kez burada acilir, pinler output yapilir.
 * Eski kodda clock ve MODER ayari her fonksiyon cagrisinda tekrar ediliyordu.
 */
void DisplayGpioInit(void) {

	/* Enable GPIOA and GPIOB clock */
	RCC->IOPENR |= (1U << 0) | (1U << 1);

	// SETUP PB1-PB8 AS output
	for (int pinNumber = SEGMENT_A_PIN_NUMBER; pinNumber <= SEGMENT_DOT_PIN_NUMBER; pinNumber++) {

		GPIOB->MODER &= ~(3U << 2 * pinNumber);
		GPIOB->MODER |= (1U << 2 * pinNumber);
	}

	// baslangicta tum segmentler sonuk (pin HIGH)
	GPIOB->BSRR = SEGMENT_ALL_PIN_MASK;

	// SETUP PA0, PA1, PA4, PA5 AS output
	for (int digitIndex = 0; digitIndex < DIGIT_COUNT; digitIndex++) {

		GPIOA->MODER &= ~(3U << 2 * digitPinNumber[digitIndex]);
		GPIOA->MODER |= (1U << 2 * digitPinNumber[digitIndex]);
	}

	// baslangicta tum digitler kapali (pin LOW)
	DigitAllCloser();
}

/*
 * 8 segmentin hepsini TEK yazmada ayarlar.
 * BSRR ust 16 bit = pini LOW yapar (segment yanar), alt 16 bit = pini HIGH yapar (segment soner).
 * ODR |= ... yapsaydik read-modify-write olurdu, arada baska interrupt girerse bozulabilirdi.
 */
void SegmentMaskWriter(int segmentMask) {

	uint32_t segmentOn = ((uint32_t) (segmentMask & 0xFF)) << SEGMENT_A_PIN_NUMBER;
	uint32_t segmentOff = (~segmentOn) & SEGMENT_ALL_PIN_MASK;

	GPIOB->BSRR = (segmentOn << 16) | segmentOff;
}

void DigitAllCloser(void) {

	// BRR = ilgili pinleri LOW yapar
	GPIOA->BRR = DIGIT_ALL_PIN_MASK;
}

void DigitOpener(int digitIndex) {

	GPIOA->BSRR = (1U << digitPinNumber[digitIndex]);
}
