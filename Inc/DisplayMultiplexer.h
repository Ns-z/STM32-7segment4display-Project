/*
 * DisplayMultiplexer.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef DISPLAYMULTIPLEXER_H_
#define DISPLAYMULTIPLEXER_H_

#include <stdint.h>

void DisplayInit(void);
void NumberShower(int number, int decimals); // NumberShower(253, 1) -> "25.3"
void TextShower(const char *text);           // en fazla 4 karakter
uint32_t DisplayTickCountGetter(void);       // watchdog kontrolu icin interrupt sayaci

#endif /* DISPLAYMULTIPLEXER_H_ */
