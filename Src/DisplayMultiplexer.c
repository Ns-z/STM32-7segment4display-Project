/*
 * DisplayMultiplexer.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "SegmentDigitController.h"
#include "CharWriter.h"
#include "DisplayMultiplexer.h"

// ekranda gosterilecek 4 digit'in mask'leri, index 0 = en sagdaki digit
// ana kod yaziyor, TIM3 interrupt'i okuyor, o yuzden volatile
static volatile unsigned char displayFrame[DIGIT_COUNT];

// TIM3 interrupt'i her calistiginda artar (watchdog bunun ilerleyip ilerlemedigine bakar)
static volatile uint32_t displayTickCount;

void DisplayInit(void) {

	DisplayGpioInit();

	/* Enable TIM3 clock */
	RCC->APBENR1 |= RCC_APBENR1_TIM3EN;

	// 16 MHz -> 1 MHz counter (1 tick = 1 us)
	TIM3->PSC = (SystemCoreClock / 1000000U) - 1U;

	// 1000 us -> 1 kHz interrupt, 4 digit oldugu icin her digit 250 Hz ile yenilenir
	TIM3->ARR = 1000U - 1U;

	// PSC ve ARR degerlerini hemen yukle, UG'nin olusturdugu update flag'ini temizle
	TIM3->EGR = TIM_EGR_UG;
	TIM3->SR = 0U;

	// update interrupt'ini ac
	TIM3->DIER = TIM_DIER_UIE;
	NVIC_SetPriority(TIM3_IRQn, 1);
	NVIC_EnableIRQ(TIM3_IRQn);

	// counter'i baslat
	TIM3->CR1 = TIM_CR1_CEN;
}

/*
 * TIM3 interrupt'i: her 1 ms'de BIR digit yakilir (multiplexing)
 *
 * SIRA ONEMLI:
 * 1. once tum digit'ler kapatilir
 * 2. segmentler yeni digit'in karakterine gore ayarlanir
 * 3. en son yeni digit acilir
 * Aksi halde segmentler degisirken onceki digit'te ghosting (hayalet goruntu) olur.
 */
void TIM3_IRQHandler(void) {

	static int activeDigitIndex = 0;

	if (TIM3->SR & TIM_SR_UIF) {

		// bu flag 0 yazilinca temizlenir (rc_w0), |= ile yazarsak diger flag'leri de siler
		TIM3->SR = ~TIM_SR_UIF;

		DigitAllCloser();
		SegmentMaskWriter(displayFrame[activeDigitIndex]);
		DigitOpener(activeDigitIndex);

		activeDigitIndex = (activeDigitIndex + 1) % DIGIT_COUNT;
		displayTickCount++;
	}
}

/*
 * Sayiyi ekrana yazar, decimals = virgulden sonraki basamak sayisi
 * NumberShower(253, 1) -> "25.3"   NumberShower(5, 1) -> " 0.5"
 * NumberShower(-52, 1) -> "-5.2"   sigmazsa "----" gosterir
 */
void NumberShower(int number, int decimals) {

	unsigned char newFrame[DIGIT_COUNT] = { 0 };
	unsigned int absoluteNumber = (number < 0) ? (unsigned int) (-number) : (unsigned int) number;
	int digitCount = 0;

	// 0.5 gibi sayilarda basa 0 koymak icin en az (decimals + 1) digit yazilir
	int minimumDigitCount = decimals + 1;

	// sayiyi sagdan sola dogru digit digit yaz
	while ((absoluteNumber > 0 || digitCount < minimumDigitCount) && digitCount < DIGIT_COUNT) {

		newFrame[digitCount] = (unsigned char) CharacterMaskGetter((char) ('0' + (absoluteNumber % 10)));

		// virgulden once gelen digit'e DOT ekle
		if (decimals > 0 && digitCount == decimals) {
			newFrame[digitCount] |= SEGMENT_DOT_MASK;
		}

		absoluteNumber /= 10;
		digitCount++;
	}

	if (absoluteNumber > 0 || (number < 0 && digitCount >= DIGIT_COUNT)) {

		// sayi ekrana sigmadi, "----" goster
		for (int digitIndex = 0; digitIndex < DIGIT_COUNT; digitIndex++) {
			newFrame[digitIndex] = SEGMENT_G_MASK;
		}

	} else if (number < 0) {

		// eksi isareti sayinin hemen soluna
		newFrame[digitCount] = SEGMENT_G_MASK;
	}

	for (int digitIndex = 0; digitIndex < DIGIT_COUNT; digitIndex++) {
		displayFrame[digitIndex] = newFrame[digitIndex];
	}
}

/*
 * Yaziyi ekrana yazar, text[0] en soldaki digit'e gider
 * 4 karakterden fazlasi kesilir, eksik kalan yerler bos birakilir
 */
void TextShower(const char *text) {

	unsigned char newFrame[DIGIT_COUNT] = { 0 };

	for (int characterIndex = 0; characterIndex < DIGIT_COUNT && text[characterIndex] != '\0'; characterIndex++) {

		newFrame[DIGIT_COUNT - 1 - characterIndex] = (unsigned char) CharacterMaskGetter(text[characterIndex]);
	}

	for (int digitIndex = 0; digitIndex < DIGIT_COUNT; digitIndex++) {
		displayFrame[digitIndex] = newFrame[digitIndex];
	}
}

uint32_t DisplayTickCountGetter(void) {

	return displayTickCount;
}
