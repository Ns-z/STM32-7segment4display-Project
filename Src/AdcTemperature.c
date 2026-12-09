/*
 * AdcTemperature.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "stm32g031xx.h"
#include "stm32g0xx.h"
#include "AdcTemperature.h"
#include "SysTickTime.h"

// Fabrika calibration degerleri (flash'ta sabit), VDDA = 3.0 V iken olculmus
#define TEMPERATURE_CAL1_ADDRESS ((const uint16_t *) 0x1FFF75A8UL) // 30 derece
#define TEMPERATURE_CAL2_ADDRESS ((const uint16_t *) 0x1FFF75CAUL) // 130 derece
#define VREFINT_CAL_ADDRESS ((const uint16_t *) 0x1FFF75AAUL)
#define CALIBRATION_VDDA_MILLIVOLT 3000

#define ADC_CHANNEL_TEMPERATURE 12 // dahili sicaklik sensoru
#define ADC_CHANNEL_VREFINT 13     // dahili voltaj referansi
#define DMAMUX_REQUEST_ADC1 5

// [0] = sicaklik, [1] = VREFINT (kanallar kucukten buyuge taranir)
static volatile uint16_t adcResultBuffer[2];
static volatile uint32_t adcSampleCount;

// DMA 2 sonucu da buffer'a tasiyinca (sequence bitince) buraya gelir
void DMA1_Channel1_IRQHandler(void) {

	if (DMA1->ISR & DMA_ISR_TCIF1) {

		// transfer complete flag'ini temizle
		DMA1->IFCR = DMA_IFCR_CTCIF1;
		adcSampleCount++;
	}
}

void AdcTemperatureInit(int sampleFrequencyHz) {

	/* Enable DMA1, ADC and TIM1 clock */
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;
	RCC->APBENR2 |= RCC_APBENR2_ADCEN | RCC_APBENR2_TIM1EN;

	// ---------- DMA1 kanal 1: ADC1->DR -> adcResultBuffer ----------
	// DMAMUX kanal numarasi DMA kanal numarasindan 1 kucuktur (DMAMUX 0 = DMA 1)
	DMAMUX1_Channel0->CCR = DMAMUX_REQUEST_ADC1;
	DMA1_Channel1->CPAR = (uint32_t) &ADC1->DR;
	DMA1_Channel1->CMAR = (uint32_t) adcResultBuffer;
	DMA1_Channel1->CNDTR = 2U;

	// memory increment, circular mode, transfer complete interrupt, peripheral ve memory 16 bit
	DMA1_Channel1->CCR = DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_TCIE
			| (1U << DMA_CCR_PSIZE_Pos) | (1U << DMA_CCR_MSIZE_Pos);
	DMA1_Channel1->CCR |= DMA_CCR_EN;

	NVIC_SetPriority(DMA1_Channel1_IRQn, 2);
	NVIC_EnableIRQ(DMA1_Channel1_IRQn);

	// ---------- ADC1: voltage regulator ve calibration ----------
	ADC1->CR = ADC_CR_ADVREGEN;
	DelayMs(2); // regulator'un oturmasi icin bekle (en az 20 us gerekli)

	ADC1->CR |= ADC_CR_ADCAL;
	while (ADC1->CR & ADC_CR_ADCAL) {
		// calibration bitince donanim bu biti kendisi siler
	}

	// dahili sicaklik sensoru ve VREFINT yolunu ac
	ADC1_COMMON->CCR |= ADC_CCR_TSEN | ADC_CCR_VREFEN;
	DelayMs(1); // sensor start-up suresi

	// sampling time = 160.5 cycle (dahili kanallar icin uzun olmali)
	ADC1->SMPR = 7U;

	// taranacak kanallar: CH12 ve CH13
	ADC1->CHSELR = (1U << ADC_CHANNEL_TEMPERATURE) | (1U << ADC_CHANNEL_VREFINT);

	// 16x oversampling, toplami 4 bit saga kaydir (tekrar 12 bit olsun)
	ADC1->CFGR2 = ADC_CFGR2_OVSE | (3U << ADC_CFGR2_OVSR_Pos) | (4U << ADC_CFGR2_OVSS_Pos);

	// DMA acik + circular, trigger = TIM1_TRGO2 (EXTSEL = 0), rising edge
	ADC1->CFGR1 = ADC_CFGR1_DMAEN | ADC_CFGR1_DMACFG | (0U << ADC_CFGR1_EXTSEL_Pos)
			| (1U << ADC_CFGR1_EXTEN_Pos);

	// ADC'yi enable et ve hazir olmasini bekle
	ADC1->ISR = ADC_ISR_ADRDY;
	ADC1->CR |= ADC_CR_ADEN;
	while (!(ADC1->ISR & ADC_ISR_ADRDY)) {
	}

	// hardware trigger'da ADSTART donusumu hemen baslatmaz, trigger'i hazir (armed) hale getirir
	ADC1->CR |= ADC_CR_ADSTART;

	// ---------- TIM1: periyodik trigger kaynagi ----------
	TIM1->PSC = (SystemCoreClock / 10000U) - 1U; // 10 kHz counter
	TIM1->ARR = (10000U / (uint32_t) sampleFrequencyHz) - 1U;

	// MMS2 = 0b0010 -> update event TRGO2 olarak cikar
	TIM1->CR2 = (TIM1->CR2 & ~TIM_CR2_MMS2) | (2U << TIM_CR2_MMS2_Pos);
	TIM1->EGR = TIM_EGR_UG;
	TIM1->CR1 = TIM_CR1_CEN;
}

uint32_t AdcSampleCountGet(void) {

	return adcSampleCount;
}

int VddaMilliVoltGet(void) {

	uint32_t vrefintRaw = adcResultBuffer[1];

	if (vrefintRaw == 0U) {
		return 0;
	}

	// VREFINT sabit oldugu icin, ham degerin kucuk olmasi VDDA'nin buyuk oldugunu gosterir
	return (int) ((CALIBRATION_VDDA_MILLIVOLT * (uint32_t) (*VREFINT_CAL_ADDRESS)) / vrefintRaw);
}

int TemperatureDeciCelsiusGet(void) {

	int vddaMilliVolt = VddaMilliVoltGet();
	int calibration30Raw = *TEMPERATURE_CAL1_ADDRESS;
	int calibration130Raw = *TEMPERATURE_CAL2_ADDRESS;

	if (vddaMilliVolt == 0 || calibration130Raw == calibration30Raw) {
		return 0;
	}

	// ham degeri, calibration'in alindigi 3.0 V referansina cevir
	int temperatureRaw = ((int) adcResultBuffer[0] * vddaMilliVolt) / CALIBRATION_VDDA_MILLIVOLT;

	// 30 derece + iki nokta arasinda lineer interpolasyon (sonuc 0.1 derece cinsinden)
	return 300 + (1000 * (temperatureRaw - calibration30Raw)) / (calibration130Raw - calibration30Raw);
}
