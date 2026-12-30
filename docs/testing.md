# What has been tested, and how

Everything here ran on a computer, with made-up signals and models of the chips written from their datasheets. **No LOOPØ board exists yet.**
The only measurement so far is the [bench test](../README.md#bench-tests) of the light sensor.

## The whole band, from pairing to an update

`firmware/tests/whole_band.c` runs every file of the band's firmware, unchanged, on made-up chips, a made-up radio and a made-up wearer.
`journey.py` lives through 48 stories with it, and through random days: hours in which something breaks every few minutes. The GreenPAK in it runs from
the same 256 bytes that go into the chip. The phone app has more stories of its own, on the same band.

| Story | What came out |
|---|---|
| Power on | A phone finds the band within 2 s. Motion and taps follow 6 s after the start: the motion chip's own long start runs beside the rest, with its real waits |
| Pairing | One phone, encrypted. Four double taps on the charger free the band for another phone |
| Pulse | 45 to 170 bpm, the worst single reading less than 2 off the beats that really were |
| Heart-rate variability | True 28, 57 and 113 ms, read 28, 55 and 114. A calm heart with 14 ms: 14 to 15, whether the light chip's clock is slow, right or fast |
| Moving arm | At most one reading in ten wrong while the arm shakes, right again at rest |
| ECG | 30 seconds without a gap, 35 beats, refused on the charger |
| Blood oxygen | Refused when moving or not worn. An estimate, not calibrated. A loose band reads too high ([light path](light-path.md)) |
| Light | With a snug band no light reaches the photodiodes without going through skin, in 458,642 simulated photons. [Results and the real tests still to do](light-path.md) |
| One night | 452 of 454 minutes of sleep found, 74 % of the sleep stages as made |
| Raw light and motion | 44,650 and 44,780 samples in half an hour, none missing |
| Double tap | One tap does nothing. Two show the battery or stop the alarm |
| Alarms for a week | On time four times without a phone, never at another time |
| On a table | The light rests, and comes back with the first movement |
| Weak radio link | Everything arrives in the end, also after the link is lost |
| Firmware hangs | Lights off after 1 second, restart after 4. Pairing and stored minutes stay |
| The program pauses | After up to 3.5 s the pulse is back within 25 s. An ECG keeps its time, with a hole of the right length |
| A chip fails | The light chip resets itself: a pulse again within 40 s. The minute log dies: one restart, then the pulse goes on without it. The motion chip is dead at the start: the phone is told, and the pulse works |
| The motion chip resets itself, or is silent for 10 minutes | The phone is told. Motion, steps and taps come back by themselves, within a minute after a reset. In the middle of a night: 449 minutes asleep of 454 made |
| The motion sensor's thread hangs | The band restarts after 30 s. An alarm that is set rings first |
| Any small part is dead: temperature, battery gauge, motor, lights, charger chip | It costs only itself. It comes back by itself once it answers, also if it was dead when the band started. An alarm rings even if the motor's chip is well only since a minute |
| The battery dips and resets the motor's and the lights' chips | Their settings are put back: the next buzz has full strength |
| A part holds the shared I2C wires down | Freed within two minutes. If nothing frees them, pulse and log go on, also after a new start and on the pack |
| The raw memory is dead at the start, or dies | Pulse and minutes go on, and raw data comes back with the chip |
| Every part but the radio is dead | A phone still gets in. When the parts answer again, everything comes back without a restart |
| The power goes, 24 times, also in the middle of a write | Every stored minute is still there |
| A fault in the middle of an ECG: light, motion, memory, wires, motor | The reading ends, no red light stays on, the pulse comes back |
| GreenPAK with its slowest and its fastest clock | Dark 1 s after the last sign of life, a reset after 7 to 9 s |
| GreenPAK blank, or the wire with the signs of life open | No light, no endless restart. The phone is told, the rest works |
| The boot loader takes 2, 6, 20 or 60 s | One extra reset at most |
| A light that will not go out | Red, infrared and the ECG part end, also when the command is lost once |
| Erasing while worn | The pulse stays between 61 and 64 for a true 62 |
| A stranger connects | Sent off after 30 seconds, or 2 minutes on a new band, without having seen a pulse |
| The radio does not start, or hangs | The band measures on, restarts with growing pauses, and loses no minute |
| The pairing memory cannot be read | Pair again, and everything is still there |
| Damaged minutes in the log | 13 good minutes behind 7 damaged ones all reach the phone after a restart |
| The memory full of rubbish | One restart and no more, all 10 minutes still there |
| Charging | 10 mA while the pack looks for metal, then 50 mA |
| Update over Bluetooth, from the app | Goes on after a lost link, is tried, kept, and thrown out by itself if it hangs |
| Restart from the app, over the update service or with the `RESTART` command | Pairing and stored minutes stay, the app sets the alarm again and it rings on time. Refused during a reading, and under 30 % battery off the charger if the band has the update service |

## The real program on an emulated ARM processor

The stories above are compiled for a PC. `firmware/tests/emu` goes a step further: the band's whole program, compiled for ARM, with the real Zephyr system, Zephyr's own
drivers for motion, motor, lights, temperature, battery gauge and minute log, and the real Bluetooth host with its real pairing. It runs in QEMU. The parts outside the processor are models.

| | Result |
|---|---|
| The fault of 0.13.0, put back on purpose | Seen: a restart every 4.1 s, and the main program never runs |
| Start | On the air after about 2.5 s, first motion reading after about 6 s |
| Every part dead, or its wires held, 63 cases, at the start and later | The main loop runs in all of them. No endless restart: at most 7 in the first minute, when the radio is dead |
| Pairing, streams, an ECG, a buzz | Pass, also while the band's clock turns over after 24.9, 48.5 and 49.7 days |
| Memory of each thread | At least 21 % free |

It cannot show Ambiq's own drivers for wires and radio (the next step does), real speed, deep sleep or current.

## The flash file itself, in a model of the Ambiq chip

The third step takes the files you flash, byte for byte, and runs them in [Renode](https://renode.io) with a model of the Apollo4: Ambiq's own drivers for wires and radio, MCUboot, and models of the parts. The model is ours, written from the datasheets, and is not published here.

| | Result |
|---|---|
| 0.13.0 | Restarts every 4.0 s, for ever |
| 0.13.1, all parts well | No restart. On the air after 2.0 s, first light reading after 2.0 s, raw signals in the memory after 23 s |
| Parts dead, silent or slow, wires held and freed, 10 cases | No restart by the watchdog. The rest of the band works |
| Radio silent, or never ready | The band restarts itself after 30 s, as planned |
| Update: start with MCUboot, a swap, a damaged image | Starts, swaps, and turns the damaged image down and keeps the old one |

This run found that the light chip and the raw memory were never selected on their wires. No earlier test could see it, because their models answered anyway. Now they do not.

The same files also run in a second model of the processor, made by another company ([Simantic](https://simantic.com), sim 0.12.0), with the same models of the parts. Result: 0.13.0 restarts for ever there too, and 14 other cases go as above. That includes the update and the damaged image. Wires held down cannot be set up in it. One thing differs: it clears a register at every restart that Ambiq says no reset clears, so with a dead radio the pauses between restarts do not grow in it.

What it cannot show: no phone connects in it, and a mistake we made in reading a datasheet would be in the models of the parts, which both runs share. Only a real board settles that.

## The parts

| Part | Test | Result |
|---|---|---|
| Firmware core | 349,431 checks, 400,000 random messages | pass |
| Light sensor driver | 1,020,963 checks against a model of the chip, with a fault and a restart of the chip at every step | pass |
| Memory driver and raw log | 445,084 checks, 400 power cuts | nothing stored was lost |
| Pulse, variability, motion cancelling, sleep | 254,000 checks | pass |
| Double tap, charging, radio, update rules | 477 bus faults, 180,038, 1,884 and 4,514 checks | pass |
| Update | MCUboot's own code, about 2,000 power cuts, one at every step | the band always starts |
| Charger pack | 4,216 checks with the simulated coils and a model of both chips | pass |
| The tests themselves | 32 faults put into the code on purpose | each one is found |
| GreenPAK | [77 checks of the circuit](../firmware/greenpak/README.md#see-it-work-no-chip-needed) at three clocks, 252 places where a wrong bit matters, 1,094 checks of the programmer | every wrong bit is noticed |
| Python, JavaScript, Dart | The same nights and ECGs through all three | same numbers |
| Phone app | Every screen at several sizes, faults, lost links | pass |
| Boards | Every connection, gap and hole read back from the Gerbers, and held against the makers' limits | pass |
| Case | Every part against every other in the CAD model | fits |

## Physics

| | Tool | Result |
|---|---|---|
| Supplies, ECG input, all loads at once | ngspice | 6 of 7 pass. **50 Hz hum fails**: about a quarter of a beat. The app takes a steady hum out afterwards |
| Antenna on a wrist | two field solvers, one is openEMS | about a quarter of the power gets out dry, 15 % damp with sweat, about 8 % when very wet. [More](numbers.md) |
| Wireless charging | ngspice and coil calculation | 36 % from cell to band, a fill in about 2.8 hours |
| Heat on the skin | 3D heat model | 40.7 °C in a 25 °C room, 42.8 °C at 35 °C |
| Static electricity | ngspice, 8 kV touch and 15 kV air | the skin contacts pass with 69 of 100 V at worst. **Two places fail**, see [open items](open-items.md) |
| Radio noise | calculation, right to about ±15 dB | the band passes with 29 dB to spare. The charger with its USB cable in is not proven |

## Run it yourself

[build-and-test.md](build-and-test.md). The software tests also run on GitHub with every change.

## What only a real band can tell

Skin, real light, real movement, radio through the air, how hard a tap must be, heat, water, static, and whether any number is right on a person.
