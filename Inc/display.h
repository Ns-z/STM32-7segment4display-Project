#ifndef DISPLAY_H
#define DISPLAY_H
#include <stdint.h>

#define DISPLAY_DIGITS 4U

/* Pin map (change here if your wiring differs):
 *   segments A..G, DP : PB1..PB8  (active LOW, common-anode display)
 *   digit 1 (rightmost): PA0, digit 2: PA1, digit 3: PA4, digit 4: PA5 (active HIGH)
 * Multiplexing runs from the TIM3 update interrupt at 1 kHz (250 Hz per digit). */

void     Display_Init(void);
void     Display_PrintInt(int32_t value, uint8_t decimals); /* 253,1 -> "25.3" */
void     Display_PrintText(const char *s);                  /* up to 4 chars */
uint32_t Display_TickCount(void);                           /* ISR heartbeat for the watchdog */

#endif
