#include "systick.h"
#include "stm32g0xx.h"

static volatile uint32_t s_ms;

void SysTick_Handler(void)
{
    s_ms++;
}

void Time_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t Millis(void)
{
    return s_ms;
}

void DelayMs(uint32_t ms)
{
    uint32_t start = s_ms;
    while ((s_ms - start) <= ms) {   /* "<=" guarantees at least ms full ticks */
        __WFI();
    }
}
