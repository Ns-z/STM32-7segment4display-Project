/*
 * WatchdogController.h
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */

#ifndef WATCHDOGCONTROLLER_H_
#define WATCHDOGCONTROLLER_H_

/* IWDG, yaklasik 2 saniye timeout (LSI / 64, reload 1000). Debugger core'u durdurunca watchdog da durur. */
int WatchdogResetCheck(void); // WatchdogInit'ten ONCE cagir, reset flag'lerini de temizler
void WatchdogInit(void);
void WatchdogKick(void);

#endif /* WATCHDOGCONTROLLER_H_ */
