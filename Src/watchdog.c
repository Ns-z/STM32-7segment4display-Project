#include "watchdog.h"
#include "stm32g0xx.h"

#define IWDG_KEY_RELOAD 0xAAAAU
#define IWDG_KEY_ENABLE 0xCCCCU
#define IWDG_KEY_ACCESS 0x5555U

bool Wdg_ResetWasWatchdog(void)
{
    bool wdg = (RCC->CSR & RCC_CSR_IWDGRSTF) != 0U;
    RCC->CSR |= RCC_CSR_RMVF;
    return wdg;
}

void Wdg_Init(void)
{
    RCC->APBENR1 |= RCC_APBENR1_DBGEN;
    DBG->APBFZ1  |= DBG_APB_FZ1_DBG_IWDG_STOP;   /* do not reset while stopped at a breakpoint */

    IWDG->KR  = IWDG_KEY_ENABLE;                 /* start (LSI turns on by itself) */
    IWDG->KR  = IWDG_KEY_ACCESS;
    IWDG->PR  = 4U;                              /* prescaler /64 -> about 500 Hz */
    IWDG->RLR = 1000U - 1U;                      /* about 2 s */
    while (IWDG->SR != 0U) { }
    IWDG->KR  = IWDG_KEY_RELOAD;
}

void Wdg_Kick(void)
{
    IWDG->KR = IWDG_KEY_RELOAD;
}
