#include "adc_temp.h"
#include "systick.h"
#include "stm32g0xx.h"

/* Factory calibration (DS12992 / RM0444): values taken at VDDA = 3.0 V */
#define TS_CAL1_ADDR      ((const uint16_t *)0x1FFF75A8UL)   /* 30 degC  */
#define TS_CAL2_ADDR      ((const uint16_t *)0x1FFF75CAUL)   /* 130 degC */
#define VREFINT_CAL_ADDR  ((const uint16_t *)0x1FFF75AAUL)
#define CAL_VDDA_MV       3000

#define ADC_CH_TEMP   12U
#define ADC_CH_VREF   13U
#define DMAMUX_REQ_ADC1 5U

/* [0] = temperature sensor, [1] = VREFINT (channels are scanned in ascending order) */
static volatile uint16_t s_buf[2];
static volatile uint32_t s_samples;

void DMA1_Channel1_IRQHandler(void)
{
    if (DMA1->ISR & DMA_ISR_TCIF1) {
        DMA1->IFCR = DMA_IFCR_CTCIF1;
        s_samples++;
    }
}

void Adc_Init(uint32_t sampleHz)
{
    RCC->AHBENR  |= RCC_AHBENR_DMA1EN;
    RCC->APBENR2 |= RCC_APBENR2_ADCEN | RCC_APBENR2_TIM1EN;

    /* --- DMA1 channel 1: ADC1->DR -> s_buf, 16-bit, circular, IRQ on complete --- */
    DMAMUX1_Channel0->CCR = DMAMUX_REQ_ADC1;     /* DMAMUX channel 0 serves DMA1 channel 1 */
    DMA1_Channel1->CPAR   = (uint32_t)&ADC1->DR;
    DMA1_Channel1->CMAR   = (uint32_t)s_buf;
    DMA1_Channel1->CNDTR  = 2U;
    DMA1_Channel1->CCR    = DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_TCIE
                          | (1U << DMA_CCR_PSIZE_Pos) | (1U << DMA_CCR_MSIZE_Pos);
    DMA1_Channel1->CCR   |= DMA_CCR_EN;
    NVIC_SetPriority(DMA1_Channel1_IRQn, 2);
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    /* --- ADC1: regulator, calibration --- */
    ADC1->CR = ADC_CR_ADVREGEN;
    DelayMs(2);                                  /* regulator start-up (>= 20 us) */
    ADC1->CR |= ADC_CR_ADCAL;
    while (ADC1->CR & ADC_CR_ADCAL) { }

    ADC1_COMMON->CCR |= ADC_CCR_TSEN | ADC_CCR_VREFEN;
    DelayMs(1);                                  /* sensor start-up time */

    ADC1->SMPR   = 7U;                           /* SMP1 = 160.5 cycles (internal channels need >= 5 us) */
    ADC1->CHSELR = (1U << ADC_CH_TEMP) | (1U << ADC_CH_VREF);
    ADC1->CFGR2  = ADC_CFGR2_OVSE | (3U << ADC_CFGR2_OVSR_Pos)   /* 16x oversampling */
                 | (4U << ADC_CFGR2_OVSS_Pos);                   /* >> 4 -> back to 12 bit */
    ADC1->CFGR1  = ADC_CFGR1_DMAEN | ADC_CFGR1_DMACFG            /* DMA, circular */
                 | (0U << ADC_CFGR1_EXTSEL_Pos)                  /* EXTSEL 0 = TIM1_TRGO2 */
                 | (1U << ADC_CFGR1_EXTEN_Pos);                  /* rising edge */

    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR |= ADC_CR_ADEN;
    while (!(ADC1->ISR & ADC_ISR_ADRDY)) { }
    ADC1->CR |= ADC_CR_ADSTART;                  /* arm the hardware trigger */

    /* --- TIM1: periodic trigger source (update event -> TRGO2) --- */
    TIM1->PSC  = (SystemCoreClock / 10000U) - 1U;               /* 10 kHz tick */
    TIM1->ARR  = (10000U / sampleHz) - 1U;
    TIM1->CR2  = (TIM1->CR2 & ~TIM_CR2_MMS2) | (2U << TIM_CR2_MMS2_Pos); /* MMS2 = update */
    TIM1->EGR  = TIM_EGR_UG;
    TIM1->CR1  = TIM_CR1_CEN;
}

uint32_t Adc_SampleCount(void)
{
    return s_samples;
}

int32_t Adc_VddaMv(void)
{
    uint32_t vref = s_buf[1];
    if (vref == 0U) return 0;
    return (int32_t)((CAL_VDDA_MV * (uint32_t)(*VREFINT_CAL_ADDR)) / vref);
}

int32_t Adc_TempDeciC(void)
{
    int32_t vdda = Adc_VddaMv();
    int32_t cal1 = *TS_CAL1_ADDR;
    int32_t cal2 = *TS_CAL2_ADDR;
    if (vdda == 0 || cal2 == cal1) return 0;

    /* bring the reading to the 3.0 V reference the calibration used */
    int32_t ts = ((int32_t)s_buf[0] * vdda) / CAL_VDDA_MV;
    return 300 + (1000 * (ts - cal1)) / (cal2 - cal1);   /* 30 degC + linear interpolation */
}
