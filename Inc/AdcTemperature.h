/*
 * AdcTemperature.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef ADCTEMPERATURE_H_
#define ADCTEMPERATURE_H_

#include <stdint.h>

/*
 * TIM1 TRGO2 -> ADC1 (CH12 dahili sicaklik sensoru + CH13 VREFINT) -> DMA1 kanal 1 (circular)
 * 16x hardware oversampling var. CPU ornekleme sirasinda hic is yapmaz.
 */
void AdcTemperatureInit(int sampleFrequencyHz);   // 1..10000 Hz
uint32_t AdcSampleCountGet(void);                 // her sequence bitiminde 1 artar
int VddaMilliVoltGet(void);                       // VREFINT calibration'indan hesaplanan besleme voltaji
int TemperatureDeciCelsiusGet(void);              // 0.1 derece cinsinden (253 = 25.3 C)

#endif /* ADCTEMPERATURE_H_ */
