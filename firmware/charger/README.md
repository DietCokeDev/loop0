# Charger pack firmware
For the CH32V003 (U4) that runs the ST25R3916B transmitter (U1) at 13.56 MHz.

**Tested on a computer, and it compiles: 5,044 bytes of 16 KB. It has never run on hardware.**

## Flash
A finished file and the commands are in [`ready-to-flash`](../ready-to-flash/README.md#charger).

A pack that sleeps does not answer the programmer. Hold its button down or plug in USB while you flash: both keep it awake. It is also awake for 5 s after it gets power.

## Build
`make test` runs the tests, about 15 seconds. For the chip you need a RISC-V GCC (`riscv64-unknown-elf`, rv32ec) and [ch32fun](https://github.com/cnlohr/ch32fun), commit b28d285. Ubuntu 24.04's GCC 13.2 gives the same file every time, byte for byte.

```bash
make firmware CH32FUN=/path/to/ch32fun/ch32fun
```

It writes `build/loop0_charger.bin` and `.hex`. SWIO is PD1. Pin 1 (PD7) drives the error light, so set the option "NRST as GPIO" once: `minichlink -D`.

## What it does
1. Slide the pack on: after 0.3 s the booster comes on, then the transmitter at its lowest drive. The button does not start it. It shows the level of the pack's cell, and starts again after the pack gave up.
2. From 1 to 2 s it compares the current with the table. Too much means metal. A coil signal that is too high means no band. Field off.
3. It then raises or lowers the drive (3.6, 4.2, 4.8, 5.1 V) by the current it measures. There is no message back from the band.
4. Every 10 minutes the band goes back to 10 mA for 4 s. The pack sees that by the current, not by the clock, and looks for metal again. No such dip for 15 minutes: metal.
5. Current near the starting level for 5 minutes means full: field off, a short top-up after 2 hours.

## When it stops
| Why | What happens then |
|---|---|
| No answer from the transmitter in two steps running, no band, metal, overload | Off. A new try after a minute, three in all. 10 good minutes make it forget earlier faults |
| The current or coil reading is dead, or its zero is out of range | The same. With a wrong zero there is no field at all |
| Metal that slipped in later | The same. The new try compares the starting current with the smallest one since you slid the pack on, so metal does not pass as part of the band |
| The slide switch lost contact for a moment | Off at once, then the same |
| The program hung and the watchdog restarted it | A minute without field first |
| 4 hours without an end | Off until you press the button or slide the pack on again. Not shown as full |
| USB is in and the pack's own cell is too hot or too cold | Off after 2 s. Goes on by itself a minute after that is over |
| The pack's cell is empty (3.2 V) | Off. Goes on when USB has filled it a little |

Red light blinking for 10 s: a fault. Steady for 10 s: full.

## Know this before you rely on it
- **Metal at the start** is found from 0.21 to 0.43 W of heating, depending on the gap.
- **Metal that slips in later** is stopped from 0.15 W on, but it can take 15 minutes. Up to 0.93 W can heat it until then. More trips the overload limit at once. All of this is simulated.
- **The band's firmware must play its part:** 10 mA of charging, no motor, lights or memory writes, in its first 3.5 s and for 4 s every 10 minutes. With a band that does not, the pack stops after 15 minutes.
- A band that is warm takes 24 mA and may not be full after 4 hours. Press the button to go on.
- Without USB the pack cannot tell how warm its own cell is. The coil has no temperature sensor.
- Every limit in `src/link_table.h` is simulated. Measure them on the first real pack and band.

`src/charger_sm.c` decides and has no hardware in it. `src/main.c` has the pins, I2C and measuring. `tests/test_main.c` runs `main.c` against our own model of both chips.
