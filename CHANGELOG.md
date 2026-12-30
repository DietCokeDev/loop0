# What changed

## Four requests from SID-6921, 30 December 2026

All four are from [SID-6921](https://github.com/SID-6921). The band's files did not change, so 0.13.1 is still the newest. **The charger's file did: use the new `charger.bin`.**

| Before | Now | Request |
|---|---|---|
| App: a day with a Ready score of 0 had no bar at all in the week | It has a small one. A test for it is new | #22 |
| Dart SDK: extra bytes behind the list of alarms were read as alarms that do not exist | It reads as many as the band says, like the Python and JavaScript SDKs | #23 |
| App: if two lists that belong together stopped matching, a wrong label, colour or page would show without a word | A test run stops there | #24 |
| Band: the settings of the motor and the lights rely on the order of two names | The build stops if the order changes | #25 |
| Charger: a drive level outside the table would have read past its end. The logic never gives one | It takes the lowest voltage. A test for it is new | #25, the lowest instead of the highest is ours |

## Firmware 0.13.1, 29 December 2026

**Do not flash anything older. Use this one.** Tested on a computer, not on a real band.

| Before | Now | From |
|---|---|---|
| With 0.13.0 a real band would never finish starting. Setting up the motion chip takes 4.9 s, before the main program runs, and the watchdog restarts the band after 4 | The main program runs at once, and the motion chip is set up beside it. Motion, steps and taps begin about 6 s after the start | [aL0NEW0LF](https://github.com/aL0NEW0LF) (#18, #20) |
| In every version so far, the light chip and the raw memory were never selected on their wires, because a setting for Zephyr was missing. **A real band would have had no pulse, HRV, oxygen, ECG or raw signals** | Both are selected | our own tests, the flash file in a model of the Ambiq chip |
| A motion chip that reset itself, or fell silent for a while, gave no steps, sleep or double tap until the next start of the band | The band sets it up again after 10 s, a minute, 10 minutes, then every hour | [aL0NEW0LF](https://github.com/aL0NEW0LF) (idea and trial, #19) |
| If the motion sensor's thread hung, nobody restarted the band | It restarts after 30 s. An alarm that is set rings first, a reading and an erasure end first. If that does not help it waits longer each time | [aL0NEW0LF](https://github.com/aL0NEW0LF) (idea and trial, #19) |
| A small part that did not answer at the start (motor, lights, temperature, battery gauge) was lost until the next start. **Without the motor, an alarm was silent** | It is tried again after 10 s, a minute, 10 minutes, then every hour, and the motor before every buzz | our own tests |
| A dip of the battery could reset the chips of the motor and the lights, and leave a weak buzz or no lights | Their settings are compared and put back | our own tests |
| While a part held the shared I2C wires down, there was no pulse, and a phone could not get in | The band frees the wires. If that does not help, it leaves them alone and measures on | our own tests |
| With the shared I2C wires held down at power-on, the main program came only half a second before the watchdog would have bitten. By then four chip drivers had waited in vain, one after the other | They start one by one, and the first that waits in vain stops the rest. The main program runs at once | our own tests |
| The raw memory was tried once, at the start | It is tried again, like the other chips | our own tests |
| App: if the link broke again just after it was back, while the app sent the alarms, the app stopped trying until somebody opened it again | It goes on trying, wherever the link breaks | a test on GitHub that failed now and then |
| With a blank GreenPAK, or a broken wire to it, the light stayed off and nobody was told | The phone gets the sensor fault flag | our own tests |

"Our own tests" are 14 new stories in which every chip breaks in every way, the whole program on an emulated ARM processor, and the flash file itself in a model of the Ambiq chip ([testing](docs/testing.md)). The missing setting escaped the older tests because their models answered without being selected. Now they do not.


[aalhoqail07](https://github.com/aalhoqail07) corrected the time limits for pairing in [SECURITY.md](SECURITY.md) (#21).

## GreenPAK: circuit, simulation and import file, 29 December 2026

The watchdog chip has its own [page](firmware/greenpak/README.md): a drawing of the circuit inside it, a simulation that anybody can run (`make greenpak`) and look at as curves, and a list
that Renesas's Go Configure can import. The chip file itself did not change. It was also simulated in Go Configure, and behaves the same there ([details](docs/greenpak.md#checked-in-renesass-own-software)).

## Firmware 0.13.0, app and kits, 29 December 2026

New features from the community, and the repairs from a full audit of the firmware: core, sensors, storage, threads, radio and charger, each read line by line and attacked with faults.
Everything ran on a computer, nothing on a real band. **Flash band and charger together.**

### New

| | From |
|---|---|
| **Up to 8 alarms, each with its days.** The band keeps them and rings without the phone. An alarm without a day rings once. The app has a page for them, and your present alarm becomes one for every day. New command `ALARMS`; `ALARM` and older apps work as before | [DietCokeDev](https://github.com/DietCokeDev) (idea, #14) |
| **Naps.** A nap of an hour or more lowers the sleep needed in the next night, and the app says why. A night in two parts, less than 3 hours apart, counts as one. A sleep across 18:00 stays whole. Days already stored are worked out again, so some scores change. Kits: `sleeps()` and `sleep_days()` | [DietCokeDev](https://github.com/DietCokeDev) (idea, #15) |
| **Restart from the app works on every band,** also on one with `band.hex`. New command `RESTART` in the firmware and all three kits. The raw signals up to the last moment are saved first | [aL0NEW0LF](https://github.com/aL0NEW0LF) (#17) |
| Heart rate apps find the band by the standard heart rate service | [BuccKyy](https://github.com/BuccKyy) (#13) |

### Repaired: safety

| Before | Now |
|---|---|
| Charger: metal that slipped in after the start could take up to 0.9 W for 4 hours | The band goes quiet for 4 s every 10 minutes and the pack looks again. It stops within 15 minutes |
| Charger: it went on with a dead current or coil reading, and with its own cell too hot or too cold | It stops |
| One command lost on the wires could leave the red, infrared or ECG part running until the next restart | Repeated until the chip has taken it |
| A temperature sensor that hangs on a good value allowed full charging current | After 10 minutes without a change: the lower current |
| Alarm buzzes on the charger could count as taps and unpair the phone | A tap that stops an alarm, or that our own motor made, never unpairs |

### Repaired: the band stops working

| Before | Now |
|---|---|
| A dead chip of the minute log stopped the band for ever, before its watchdog ran | The watchdog runs first, and the band works without its log |
| The radio's thread had too little memory for an ECG start at a bad moment | Twice as much, and a guard that restarts the band instead of damaging data |
| One bad transfer, or a pause of 2 to 4 s, switched the pulse off until the next restart | Set up again after 10 s, then more and more rarely |
| A raw data chip that failed held the band for up to 3 minutes, and the watchdog restarted it | 0.6 s at most for a page |

### Repaired: wrong numbers

| Before | Now |
|---|---|
| Erasing the log while worn made the pulse read up to 160 for a true 62 | One sector a second, and lost samples are filled in: 61 to 64 |
| Light samples were lost unseen, and a calm heart's variability read 19 ms for a true 14 | None lost: 13 to 15 |
| A table or a sleeve gave a pulse now and then, and minutes of it went into the log | A minute needs 10 clear seconds. None in 300 simulated hours |
| Shaking with a steady arm, as on a bicycle, counted as sleep. So did a motion chip that had stopped | Neither does |
| An ECG with lost samples was joined together | The hole stays a hole, in its right length |

### Repaired: lost data

| Before | Now |
|---|---|
| A minute log that did not answer at the start lost up to 204 minutes | Nothing is written until it can be read. Tried again every minute |
| One failed transfer marked a good block of the raw log as bad for ever | Only a block that really fails is given up |
| Power lost while erasing: some of the erased data came back, and numbers started again at 0 | A mark on the chip says what is erased. The rest is erased at the next start |
| After an erase and a restart a new phone could not get the log | It can |

### Repaired: radio, privacy, update

| Before | Now |
|---|---|
| Anybody could connect, stay, and keep your phone out | A link that does not pair ends after 30 seconds, or after 2 minutes on a new band |
| An unpaired phone could get the pulse and events | Only a paired phone gets them. The battery level is still public ([SECURITY.md](SECURITY.md)) |
| A radio that failed or fell silent stayed away until the battery was empty, and one that hung restarted the band for ever | The band measures on without it and tries again after 30 s, 10 min, 1 h, 6 h, then once a day |
| Damaged pairing memory locked you out | Pair again. Your minutes stay |
| New firmware was kept after 30 seconds with a phone, without proof that it can store anything | After 3 minutes and a stored minute |
| The app said the band was empty although one of the two erasures had failed | It says so only when both worked |
| The Python kit took the first band it heard | It takes the nearest, and does not guess between two |

The pictures on the front page load faster: half the size, the same look (reported by [robomaniac](https://github.com/robomaniac), #16).

Still open: [the list](docs/open-items.md#firmware).

## Firmware 0.12.2, 29 December 2026

Two faults that could lose stored data are fixed, also in the finished [files to flash](firmware/ready-to-flash). Tested on a computer, not on a real band.

| Before | Now | From |
|---|---|---|
| Data loss: after a restart the band gave up on a sector of the minute log when its first 5 records were damaged. If that was the newest sector, the next minute erased it, with every good record in it: up to 199 minutes | Only blank places end the search early. Good records behind damaged ones are found and kept. New tests cover every number of damaged records, a full and a wrapped log, power cuts and random damage | Ahnaf Shahriar (Simantic) found it |
| The raw signal log made the same mistake: 4 damaged pages at the start of its newest block cost the other 60, about 15 minutes of raw signals | It looks at every page of the block | Looking for more of the same |
| Rubbish in the memory has a right checksum once in 65,536 places, and could hide the old minutes | A record counts only in its own place | the same |
| The search at the start did not feed the watchdog. With a memory full of rubbish, reading all of it takes 11 s and the watchdog allows 4 | It feeds the watchdog while it searches, so the band starts | the same |

Still open: [failed reads at the start](docs/open-items.md#firmware).

## Phone app and pages, 28 December 2026

| Before | Now | From |
|---|---|---|
| The app could restart the band only as part of an update | "Restart the band" on the Band page. Only for a band with the update service. Tested on a computer, not on a real band | aL0NEW0LF (#9, #11) |
| Nobody had tried the new variability filter on real wrist data | [Tried](https://github.com/Het-Bhavsar/loop0/pull/5#issuecomment-8145256469) on 583 stretches of 40 seconds of sleep, one person, another band's sensor: readings more than twice too high went from 37 to 10 | LeonardSEO (#4) |
| You needed a program to look into the boards | Two boards and the processor sheet open in the browser, from the README | SunboX (#10) |
| | Version E7B is certified open source hardware: [OSHWA IN000109](https://certification.oshwa.org/in000109.html) | |

## Firmware 0.12.1, 28 December 2026

Fixes from people who read and tested E8. Thank you. Tested on a computer, not on a real band.

| Before | Now | From |
|---|---|---|
| A few minutes gave a variability (RMSSD) more than twice too high, because beats found at the wrong moment slipped through | Such beats are left out. On made-up minutes with glitches in the light, none of 40 read twice too high, before it was 13 | LeonardSEO found it on real wrist data (#4), DietCokeDev fixed it (#5) |
| With a broken light sensor, the band refused an ECG or a blood oxygen reading with "charging" | It says that the sensor does not answer | DietCokeDev (#1) |
| The app used parts that Flutter 3.50 calls outdated, so its tests did not start on GitHub | It uses Flutter's new packages. The tests run with a fixed Flutter version | SID-6921 (#8), aL0NEW0LF (#6) |
| On Windows, Git changed files and their checksums no longer matched | Git leaves them alone | aL0NEW0LF (#6) |
| Some lines in the docs were out of date | Corrected | aL0NEW0LF (#7) |
| The four protocol files had to be changed by hand | [`protocol/generate.py`](protocol/README.md) writes them from one file | aL0NEW0LF asked for it (#7) |
| A test on Linux stopped before it could report, and nothing ran the tests on GitHub | Both already in E8 | dnerever sent both first (#2, #3) |

Still open: in very noisy light the variability still reads too high.

Corrected in the docs: the 15 % of radio power given for a soaked band is for one that is damp with sweat. When it is very wet, about 8 % gets out, simulated.

## E8, 26 December 2026

The first version with everything in it: boards, case, firmware, phone app and tests. Nothing has been built yet. All results are from a computer,
apart from the [bench test](README.md#bench-tests) of the light sensor.

### In short

- The band has a **new antenna**, because the metal frame lost nearly all its radio power when the band was damp with sweat.
- It **charges the way WHOOP does**, at 13.56 MHz.
- There is a **phone app** for iPhone and Android.
- The band can be **updated over Bluetooth**.
- The boards now fit what real factories say they can make.

### Boards

| Before | Now | Why |
|---|---|---|
| The metal frame was the antenna | A copper strip inside a plastic frame | With a band damp with sweat about 2 % of the power got out. Now 15 % damp and about a quarter dry, simulated |
| The frame was also the ECG contact | A steel finger pad of its own | The antenna and the ECG no longer share metal |
| Charging coils at a low frequency | 13.56 MHz, new charger, coil and receiver | The same way as WHOOP |
| Main board 0.5 mm thick | 0.8 mm, larger pads on the laser holes | JLCPCB makes 8-layer boards like this from 0.8 mm |
| Flex tails made for the thin main board | The sensor board's and the coil's tail are 0.3 mm longer | The thicker main board lifts the top of the pod. The plug would have missed its socket |
| One resistor per skin contact | A spark clamp first, then two resistors in a row | A strong spark put 476 V on a part made for 100 V. Now 69 V |
| No supply of its own for the radio's clock | A small quiet regulator | Ambiq asks for it |
| Thin power tracks in places | Wider tracks for battery, supply and motor | Less loss and heat |
| Most BOM lines without an order code | Maker and part number on every part, LCSC code on all that LCSC sells | You can buy from the list |
| Four EasyEDA projects | One project, `Loop0.epro2`, with all four boards | Easier to find your way |

Because the skin contacts changed, a qualified person must approve them again.

### Case

- Plastic frame with the antenna strip and the steel finger pad. The pod is 0.3 mm taller.
- New light guides, light windows, lock tab and band tongue as their own files.
- **Drawings** of every main part, as PDF with sizes. No tolerances yet.

### Firmware

New:

- Update over Bluetooth, signed. If the new software fails, the old one comes back by itself.
- Double tap: shows the battery, or stops the alarm.
- The light rests when nobody wears the band, and comes back when you put it on.
- Deep sleep and a slower radio link to save battery.
- Sleep stages and blood oxygen, both as estimates.
- Raw light, motion and ECG stored on the band and sent on request.
- GreenPAK chip file, with a programmer and its tests.
- Both programs now compile for their real chips. **Finished files to flash** for the band, the charger and the GreenPAK, with the commands.

Fixed:

- The charger chip, the motor driver and the light driver stayed awake and drained the battery. They sleep now.
- The band's clock went wrong after 49.7 days without a restart.
- A lost phone would have owned the band for ever. Four double taps on the charger now make the band forget its phone.
- A radio that starts slowly no longer makes the watchdog restart the band.
- If the temperature sensor stops answering, the last reading is no longer shown as if it were new. The band then charges slowly.
- A broken Bluetooth download goes on where it stopped.
- The band charges with 50 mA, set for the chosen battery, and with 10 mA while the charger looks for metal.

### Phone app and SDK

- New app: recovery, strain, pulse, sleep, ECG, blood oxygen, wake-up buzz, export of all data.
- ECG shows the right way up on either wrist, and a steady mains hum is taken out.
- New Dart SDK beside Python and JavaScript. All three give the same numbers.

### Tests and documents

- The whole band runs on a computer, from pairing to an update: 13 stories, and 5 more from the app.
- Simulated: antenna, charging, heat, static electricity, radio noise, and light through the skin.
- The software tests run on GitHub with every change.
- New pages: [start here](docs/start-here.md), [testing](docs/testing.md), [charging](docs/charging.md), [ECG manual](docs/ecg-manual.md), [light path](docs/light-path.md), [blood oxygen](docs/blood-oxygen.md), [sleep and rhythm](docs/sleep-and-rhythm.md).

### Known problems

- A spark onto the USB contact of the charger can go over the limit of one chip.
- Mains hum in the ECG is larger than I want before the app filters it.
- A loose band reads too much oxygen and cannot tell.
- The skin gets warm while charging: about 41 °C in a normal room.

The full list: [open items](docs/open-items.md).

## E7, 25 December 2026

First public version: boards, case, band firmware, protocol, and the Python and JavaScript SDK.
