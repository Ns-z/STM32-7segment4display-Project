/*
 * SegmentDigitController.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef SEGMENTDIGITCONTROLLER_H_
#define SEGMENTDIGITCONTROLLER_H_

#include <stdint.h>

#define DIGIT_COUNT 4

/* 7 segment bit sirasi: bit0 = A ... bit6 = G, bit7 = DOT */
#define SEGMENT_A_MASK 0x01
#define SEGMENT_B_MASK 0x02
#define SEGMENT_C_MASK 0x04
#define SEGMENT_D_MASK 0x08
#define SEGMENT_E_MASK 0x10
#define SEGMENT_F_MASK 0x20
#define SEGMENT_G_MASK 0x40
#define SEGMENT_DOT_MASK 0x80

void DisplayGpioInit(void);
void SegmentMaskWriter(int segmentMask);
void DigitAllCloser(void);
void DigitOpener(int digitIndex);

#endif /* SEGMENTDIGITCONTROLLER_H_ */
