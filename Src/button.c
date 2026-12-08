#include "button.h"
#include "systick.h"
#include "stm32g0xx.h"

#define DEBOUNCE_MS 50U

static volatile bool     s_pressed;
static volatile uint32_t s_lastMs;

void EXTI0_1_IRQHandler(void)
{
    if (EXTI->FPR1 & EXTI_FPR1_FPIF0) {
        EXTI->FPR1 = EXTI_FPR1_FPIF0;            /* write 1 to clear */
        uint32_t now = Millis();
        if ((now - s_lastMs) >= DEBOUNCE_MS) {
            s_lastMs = now;
            s_pressed = true;
        }
    }
}

void Button_Init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOBEN;

    /* PB0: input with pull-up */
    GPIOB->MODER &= ~(3U << 0);
    GPIOB->PUPDR  = (GPIOB->PUPDR & ~(3U << 0)) | (1U << 0);

    /* EXTI line 0 <- port B, falling edge */
    EXTI->EXTICR[0] = (EXTI->EXTICR[0] & ~EXTI_EXTICR1_EXTI0_Msk) | (1U << EXTI_EXTICR1_EXTI0_Pos);
    EXTI->FTSR1 |= EXTI_FTSR1_FT0;
    EXTI->IMR1  |= EXTI_IMR1_IM0;

    NVIC_SetPriority(EXTI0_1_IRQn, 2);
    NVIC_EnableIRQ(EXTI0_1_IRQn);
}

bool Button_Pressed(void)
{
    if (s_pressed) {
        s_pressed = false;
        return true;
    }
    return false;
}
