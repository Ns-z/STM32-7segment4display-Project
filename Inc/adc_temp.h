#ifndef ADC_TEMP_H
#define ADC_TEMP_H
#include <stdint.h>

/* Timer-triggered ADC1 + DMA (circular):
 *   TIM1 TRGO2 --> ADC1 sequence {CH12 internal temp sensor, CH13 VREFINT}
 *   16x hardware oversampling, results moved by DMA1 channel 1.
 * No CPU time is used for sampling; the DMA transfer-complete IRQ only counts samples. */

void     Adc_Init(uint32_t sampleHz);   /* sampleHz: 1..10000 */
uint32_t Adc_SampleCount(void);         /* increments once per finished sequence */
int32_t  Adc_VddaMv(void);              /* supply voltage from VREFINT calibration */
int32_t  Adc_TempDeciC(void);           /* temperature in 0.1 degC, VDDA-compensated */

#endif
