# STM32G031 sensor node

Bare-metal firmware for a NUCLEO-G031K8. It reads the chip's internal temperature sensor and its own
supply voltage, shows the values on a 4-digit 7-segment display and sends a log line over UART once a
second. There is no HAL and no RTOS. Every peripheral is set up by writing registers through the CMSIS
headers.

The project started as a driver for a 4-digit 7-segment display. After that worked I extended it to
use the rest of what a Cortex-M0+ part offers (timers, ADC, DMA, EXTI, watchdog) and to see how they
fit together when nothing is hidden behind a library.

![NUCLEO-G031K8 running the sensor node, temperature on the display](Docs/board.png)

## What it does

The button cycles through three views on the display:

| View | Shows | Example |
|---|---|---|
| 1 | Die temperature in degrees C | `25.3` |
| 2 | Supply voltage (VDDA) in mV | `3291` |
| 3 | Uptime in seconds | `42` |

Once a second a line like this goes out on USART2 (115200 8N1, through the ST-LINK virtual COM port):

```
T=25.3 C VDDA=3291 mV up=42 s
```

If the previous boot ended in a watchdog reset, the first line after reset is `RESET: watchdog`.

## Hardware

| Part | Notes |
|---|---|
| NUCLEO-G031K8 | STM32G031K8, Cortex-M0+, 16 MHz internal oscillator (HSI), no PLL used |
| 4-digit 7-segment display | common anode, segments are driven active low |
| Push button | between PB0 and GND, the internal pull-up is used. The Nucleo-32 board has no user button |

Wiring:

| Signal | Pin | Level that turns it on |
|---|---|---|
| Segments A to G | PB1 to PB7 | low |
| Segment DOT | PB8 | low |
| Digit 1 (rightmost) | PA0 | high |
| Digit 2 | PA1 | high |
| Digit 3 | PA4 | high |
| Digit 4 (leftmost) | PA5 | high |
| UART TX | PA2 (AF1) | ST-LINK VCP |
| Button | PB0 | low when pressed |

Wiring diagram:

![Wiring between the NUCLEO-G031K8, the 7-segment display and the button](Docs/schematic.png)

## How the pieces connect

```mermaid
flowchart LR
    TIM1["TIM1<br/>10 Hz"] -- "TRGO2 trigger" --> ADC["ADC1<br/>temperature + VREFINT<br/>16x oversampling"]
    ADC -- "DMA1 ch1<br/>circular" --> BUF["result buffer"]
    BUF -- "DMA IRQ<br/>sample counter" --> MAIN["main loop<br/>sleeps in WFI"]
    BTN["button PB0"] -- "EXTI0" --> MAIN
    MAIN --> FRAME["frame buffer"]
    TIM3["TIM3 ISR<br/>1 kHz"] -- "reads" --> FRAME
    TIM3 --> DISP["4-digit display"]
    MAIN --> MSG["log line"]
    MSG -- "DMA1 ch2" --> UART["USART2 TX"]
    MAIN -- "kick if both IRQs alive" --> IWDG["IWDG"]
```

The main loop does very little. It goes to sleep with `WFI`, wakes on any interrupt, and checks a few
flags: a new ADC sample, a button press, the one second log timer and the watchdog timer. Sampling,
display refresh and UART transmission all happen without the CPU copying data around.

## Interrupts

| IRQ | Source | Priority | What the handler does |
|---|---|---|---|
| `TIM3_IRQHandler` | TIM3 update, 1 kHz | 1 | drives the next digit of the display |
| `DMA1_Channel1_IRQHandler` | ADC sequence finished | 2 | clears the flag, increments the sample counter |
| `EXTI0_1_IRQHandler` | falling edge on PB0 | 2 | debounce check, sets the pressed flag |
| `DMA1_Channel2_3_IRQHandler` | UART transfer finished | 3 | stops the channel, marks the buffer free |
| `SysTick_Handler` | 1 ms tick | 3 | increments the millisecond counter |

The display has the highest priority because a late refresh shows up as flicker. UART completion can
wait.

## Display multiplexing

The four digits share the same eight segment lines, so only one digit can be lit at a time. TIM3 fires
every millisecond and each interrupt lights the next digit, which gives every digit a refresh rate of
250 Hz (each one is on 25 % of the time).

```mermaid
flowchart TD
    A["TIM3 update interrupt"] --> B["switch all digits off"]
    B --> C["write the segment pattern of the next digit<br/>(one BSRR write)"]
    C --> D["switch the next digit on"]
    D --> E["advance digit index (0 to 3)"]
```

The order matters. If the segments are changed while the old digit is still on, the old digit briefly
shows part of the new character (ghosting). The segment pins are written with a single `BSRR` access
instead of read-modify-write on `ODR`, so a pattern change cannot be torn by another interrupt.

Characters are stored as one byte each, one bit per segment:

| Bit | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|
| Segment | DOT | G | F | E | D | C | B | A |

`'7'` is segments A, B and C, so `0b00000111` = `0x07`. The font is two small tables (digits and
letters) in `CharWriter.c`. Letters that cannot be drawn sensibly on seven segments (K, M, V, W, X) are
left blank.

`NumberShower(253, 1)` puts `25.3` on the display, so the temperature can be shown with one decimal
without any floating point.

## ADC and temperature

TIM1 produces a periodic trigger (TRGO2 on the update event). Each trigger makes ADC1 convert two
channels in sequence: the internal temperature sensor (CH12) and the internal voltage reference
(CH13). Each channel is oversampled 16 times in hardware and shifted back to 12 bits. DMA1 channel 1
moves the two results into a buffer in circular mode, and a transfer-complete interrupt increments a
counter so the main loop knows there is something new.

Why the reference channel is read as well: the ADC result depends on the supply voltage. The internal
reference is a fixed voltage, so reading it shows what VDDA really is, and the temperature reading can
be corrected for it. The factory calibration values were measured at 3.0 V, and the Nucleo runs at
about 3.3 V.

```
VDDA [mV]   = 3000 * VREFINT_CAL / vrefint_raw
ts_at_3V0   = ts_raw * VDDA / 3000
T [0.1 C]   = 300 + 1000 * (ts_at_3V0 - TS_CAL1) / (TS_CAL2 - TS_CAL1)
```

`TS_CAL1` (30 C), `TS_CAL2` (130 C) and `VREFINT_CAL` are stored in system memory by ST
(`0x1FFF75A8`, `0x1FFF75CA`, `0x1FFF75AA`). The ADC is calibrated once at start (`ADCAL`), and the
internal channels use the longest sampling time (160.5 cycles).

The sensor sits on the die, so after power-up the reading is a few degrees above room temperature.

## UART with DMA

The CPU only fills a buffer, points DMA1 channel 2 at it and enables the channel. DMAMUX routes the
USART2 TX request to that channel and the DMA writes the bytes into `TDR`. When the count reaches zero
the interrupt marks the buffer free. The log line lives in a `static` buffer because DMA keeps reading
it after the function that started the transfer has returned.

## Button

PB0 is an input with the internal pull-up, so it reads high until the button pulls it to ground. EXTI
line 0 is mapped to port B and triggers on the falling edge. The handler ignores edges that come less
than 50 ms after the last accepted one (contact bounce) and sets a flag. The main loop handles it.

## Watchdog

The independent watchdog is set to about 2 s (LSI / 64, reload 1000). It is not kicked on every loop
pass. Every 500 ms the main loop checks whether the TIM3 interrupt count and the ADC sample count both
changed. Only then it kicks.

| TIM3 running | ADC DMA running | Result |
|---|---|---|
| yes | yes | watchdog kicked |
| no | yes | no kick, reset after about 2 s |
| yes | no | no kick, reset after about 2 s |

A kick on every pass would hide a dead interrupt source because the main loop keeps running without
it. After a watchdog reset the firmware reports it over UART. The watchdog is frozen while the debugger
halts the core.

## Project structure

```
Inc/                       Src/
  SegmentDigitController.h   SegmentController.c    segment and digit GPIO, BSRR writes
  CharWriter.h               CharWriter.c           font tables, character to segment mask
  DisplayMultiplexer.h       DisplayMultiplexer.c   TIM3 ISR, frame buffer, NumberShower, TextShower
  AdcTemperature.h           AdcTemperature.c       TIM1 trigger, ADC1, DMA, temperature and VDDA maths
  UartDma.h                  UartDma.c              USART2 TX with DMA
  ButtonController.h         ButtonController.c     EXTI0, debounce
  WatchdogController.h       WatchdogController.c   IWDG, reset cause
  SysTickTime.h              SysTickTime.c          1 ms tick, MillisGet, DelayMs
                             main.c                 start-up order and the event loop
```

## Building

1. Create an STM32CubeIDE project for the STM32G031K8 (an empty project is fine, no HAL needed) and
   keep the generated startup file and `system_stm32g0xx.c`.
2. Copy `Src/` and `Inc/` into the project and add `Inc/` to the include paths.
3. Make sure `STM32G031xx` is defined.
4. Build and flash through the ST-LINK. Open the virtual COM port at 115200 baud to see the log.

The firmware builds without warnings with `-Wall -Wextra` using `arm-none-eabi-gcc` for Cortex-M0+
and ends up at about 7 KB of flash and 0.4 KB of RAM.

## Known limitations

- The two ADC results are read separately while DMA may write them. The sample rate is 10 Hz and the
  values are read right after the counter changes, so a clash is unlikely, but it is not guaranteed.
  Copying both values in the DMA interrupt would remove the problem.
- If a log line is due while the previous UART transfer is still running, it is skipped. A ring buffer
  would fix that.
- The start-up loops that wait for ADC calibration and `ADRDY` have no timeout, and the watchdog is
  only enabled after them.
- Display brightness is fixed (25 % duty per digit). `TextShower` cannot draw the decimal point.


## References

- RM0444, STM32G0x1 reference manual (ADC, DMA, DMAMUX, EXTI, IWDG, timers)
- STM32G031 datasheet (factory calibration values, electrical characteristics)
- Nucleo-32 board user manual (pin and solder bridge information)

## Author

**Enes Gazioglu**

Embedded Systems • STM32 • C • Microcontrollers
