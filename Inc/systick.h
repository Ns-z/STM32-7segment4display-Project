#ifndef SYSTICK_H
#define SYSTICK_H
#include <stdint.h>

void     Time_Init(void);          /* 1 ms SysTick tick */
uint32_t Millis(void);
void     DelayMs(uint32_t ms);     /* at least ms milliseconds, sleeps in WFI */

#endif
