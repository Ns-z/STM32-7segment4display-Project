/*
 * STM32G031 sensor node (NUCLEO-G031K8), bare-metal CMSIS, no HAL
 *
 *   TIM3 IRQ  -> 4-digit 7-segment multiplexing (1 kHz)
 *   TIM1 TRGO -> ADC1 (temp sensor + VREFINT, 16x oversampling) -> DMA1 ch1 (circular)
 *   DMA1 ch2  -> USART2 TX logging (1 Hz)
 *   EXTI0     -> button on PB0 cycles the display mode
 *   IWDG      -> only kicked while the display IRQ and the ADC DMA are both alive
 *
 * The main loop sleeps in WFI and only handles flags set by the interrupts.
 */
#include "stm32g0xx.h"
#include <stdio.h>
#include "systick.h"
#include "display.h"
#include "adc_temp.h"
#include "uart_dma.h"
#include "button.h"
#include "watchdog.h"

#define ADC_SAMPLE_HZ    10U
#define UART_PERIOD_MS   1000U
#define WDG_CHECK_MS     500U

typedef enum { VIEW_TEMP, VIEW_VDDA, VIEW_UPTIME, VIEW_COUNT } View;

static void ShowView(View v)
{
    switch (v) {
    case VIEW_TEMP:   Display_PrintInt(Adc_TempDeciC(), 1);     break;  /* 25.3 */
    case VIEW_VDDA:   Display_PrintInt(Adc_VddaMv(), 0);        break;  /* 3291 */
    default:          Display_PrintInt((int32_t)(Millis() / 1000U), 0); break;  /* seconds */
    }
}

int main(void)
{
    static char msg[48];
    static const char wdgMsg[] = "RESET: watchdog\r\n";

    bool wasWdg = Wdg_ResetWasWatchdog();

    Time_Init();
    Display_Init();
    Display_PrintText("INIT");
    Uart_Init();
    Button_Init();
    Adc_Init(ADC_SAMPLE_HZ);

    if (wasWdg) {
        Uart_SendDma(wdgMsg, (uint16_t)(sizeof(wdgMsg) - 1U));
    }

    while (Adc_SampleCount() == 0U) { __WFI(); }   /* wait for the first valid sample */
    Wdg_Init();

    View     view = VIEW_TEMP;
    uint32_t lastSamples = 0U, lastUartMs = Millis(), lastWdgMs = Millis();
    uint32_t wdgDisp = Display_TickCount(), wdgAdc = Adc_SampleCount();

    for (;;) {
        __WFI();

        if (Button_Pressed()) {
            view = (View)((view + 1U) % VIEW_COUNT);
            lastSamples = 0U;                       /* force a display refresh */
        }

        uint32_t samples = Adc_SampleCount();
        if (samples != lastSamples) {
            lastSamples = samples;
            ShowView(view);
        }

        if ((Millis() - lastUartMs) >= UART_PERIOD_MS) {
            lastUartMs += UART_PERIOD_MS;
            int32_t t = Adc_TempDeciC();
            int len = snprintf(msg, sizeof(msg), "T=%s%d.%d C VDDA=%d mV up=%d s\r\n",
                               (t < 0) ? "-" : "", (int)((t < 0 ? -t : t) / 10),
                               (int)((t < 0 ? -t : t) % 10), (int)Adc_VddaMv(),
                               (int)(Millis() / 1000U));
            if (len > 0) Uart_SendDma(msg, (uint16_t)len);   /* skipped if still busy */
        }

        if ((Millis() - lastWdgMs) >= WDG_CHECK_MS) {
            lastWdgMs = Millis();
            uint32_t d = Display_TickCount(), a = Adc_SampleCount();
            if (d != wdgDisp && a != wdgAdc) Wdg_Kick();     /* both interrupt sources alive */
            wdgDisp = d;
            wdgAdc  = a;
        }
    }
}
