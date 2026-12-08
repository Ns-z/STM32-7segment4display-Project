#ifndef WATCHDOG_H
#define WATCHDOG_H
#include <stdbool.h>

/* IWDG, about 2 s timeout (LSI / 64, reload 1000). Frozen while the debugger halts the core. */

void Wdg_Init(void);
void Wdg_Kick(void);
bool Wdg_ResetWasWatchdog(void);   /* call before Wdg_Init(); also clears the reset flags */

#endif
