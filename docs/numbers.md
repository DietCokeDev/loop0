# Numbers

All from the CAD model, calculation or simulation. **None measured.**

## Size

| | |
|---|---|
| Pod | 37.6 × 24.8 × 10.4 mm |
| With the frame | 43.3 × 25 mm, 11.6 mm to the top of the knit |
| Weight | about 12.4 g and 3.5 g of knit |
| Charger pack | 46.6 × 37.6 × 13.1 mm, 19.6 mm with its skirts |

## Antenna

Own field solver, checked against openEMS and two dipoles with known answers. The pod as it is now, on a wrist of skin, fat, muscle and bone. Worst Bluetooth channel.

| Case, worn | Power that gets out |
|---|---|
| Dry | 23 to 27 %, 22 % when worn tight |
| Finger on the pad, during an ECG | 24 %, 19 % on the finest grid |
| Damp, 10 % sweat in the knit | 15 %, 13 % on the finest grid |
| Damp, and a finger on the pad | 8.4 % |
| Very wet, 40 % water in the knit | 7.9 % |

Our own limit is 10 %, so the last two are just under it. Dry and worn snugly, 96 to 99 of 100 simulated units stay inside our limits with ordinary part tolerances, depending on how finely the space is cut up; worn loose it is 78. Damp, or with a finger on the pad, it is 98, but only 70 to 74 on the finest grid. An earlier design used a metal frame as the antenna: 11 to 13 % dry, about 2 % with the same 10 % sweat. The real figure may be 1 to 2 dB lower than the model. Nothing is measured.

## Charging

| | |
|---|---|
| Frequency | 13.56 MHz |
| Pack's cell (450 mAh) to band, at 50 mA | 36 % |
| One full pack | 0.85 fills of the band |
| Hottest skin while charging at 50 mA, air 25 / 35 °C | 40.7 / 42.8 °C, good to about 2 °C. From 41 °C the band goes down to 24 mA: 38.7 / 40.7 °C |

More in [charging.md](charging.md).

## Battery

The 120 mAh cell: 12 days likely, 8 at worst, by calculation from the datasheets. This needs the processor's deep sleep and the slow Bluetooth link, and neither has run on a chip.

| | |
|---|---|
| The phone refuses the slow link | about 10 days |
| Off the wrist | about 240 µA with the light resting, 470 µA with it on |

## Memory

512 MB NAND holds about 23 days of light and motion at 25 records a second plus ECG recordings. The 8 MB NOR holds more than 200 days at one record a minute.

## Tests on a PC, with made-up signals and models of the chips

| Test | Checks |
|---|---|
| Core: pulse, ECG, touch, lights, alarms, protocol | 349,431 |
| ADPD4100 driver against a model of the chip | 1,020,963 |
| NAND driver and raw log, with 400 power cuts and 59 bad blocks | 445,084 |
| Variability, motion filter, sleep, blood oxygen | 254,000 |
| Charging current, against a model of the charger chip | 180,038 |
| Bluetooth code on a made-up radio | 1,884 |
| New firmware: the band's rules | 4,514 |
| New firmware: MCUboot's own code, about 2,000 power cuts, one at every step | about 10 million |
| Double tap, with the maker's driver on a made-up motion chip | 477 bus faults tried |
| The band's main loop on made-up hardware | 23 cases |
| Whole band on a PC | 48 stories, and 190 random days in which parts keep failing |
| The real program on an emulated ARM, with every part dead or its wires held | 63 cases |
| The flash files themselves in a model of the Ambiq chip (Renode) | 16 cases |
| The same files in a second company's model of it (Simantic) | 14 cases |
| Charger pack | 4,216 |
| GreenPAK circuit alone, from its 256 bytes, at three clocks | 77 |
| GreenPAK chip file, and its programmer | 93 and 1,094 |

The phone app adds 147 tests: every screen on five phone sizes, and the whole app against the band's firmware. The Dart SDK adds 41. The band firmware (176 KB of 1,952 KB)
and the charger firmware compile for their chips.

They show that the code does what was meant, not that the band is accurate.

| Signal test | Result |
|---|---|
| Pulse, 40 to 200 bpm, three noise levels | worst error 0.94 bpm |
| Pulse with a swinging arm | 1.6 bpm off on average, 45.8 without the motion filter |
| Arm swinging at exactly the pulse rate | wrong by 19.5 bpm |
| RMSSD, 25 to 117 ms | within 4 % |
