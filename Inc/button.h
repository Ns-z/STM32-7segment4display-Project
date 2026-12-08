#ifndef BUTTON_H
#define BUTTON_H
#include <stdbool.h>

/* Button between PB0 and GND (internal pull-up), falling edge on EXTI line 0, 50 ms debounce.
 * NUCLEO-32 boards have no user button, so wire an external one (PB0 = D3, check UM2591). */

void Button_Init(void);
bool Button_Pressed(void);   /* true once per press, clears the flag */

#endif
