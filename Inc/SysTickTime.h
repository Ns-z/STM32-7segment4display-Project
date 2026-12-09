/*
 * SysTickTime.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef SYSTICKTIME_H_
#define SYSTICKTIME_H_

#include <stdint.h>

void TimeInit(void);                    // 1 ms'lik SysTick interrupt'i
uint32_t MillisGet(void);               // reset'ten beri gecen ms
void DelayMs(uint32_t delayMilliSecond);

#endif /* SYSTICKTIME_H_ */
