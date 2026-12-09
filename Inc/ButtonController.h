/*
 * ButtonController.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef BUTTONCONTROLLER_H_
#define BUTTONCONTROLLER_H_

/*
 * Buton PB0 ile GND arasina baglanir (internal pull-up), EXTI hat 0, falling edge, 50 ms debounce.
 * NUCLEO-32 kartlarinda user button yok, harici buton lazim (PB0 = D3, UM2591'den kontrol et).
 */
void ButtonInit(void);
int ButtonPressedCheck(void); // basildiysa 1 doner ve flag'i temizler

#endif /* BUTTONCONTROLLER_H_ */
