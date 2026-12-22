# 27-key-music-keyboard

A zero-dependency 27-key (`3×9` matrix) musical synthesizer and non-blocking song sequencer for the **Arduino Mega 2560**, paired with dual-piezo audio output and Serial control.

- **Wokwi Simulation:** https://wokwi.com/projects/484105547481877505

## Hardware & Pin Map

| Signal / Component | Pin(s) | Notes |
| :--- | :--- | :--- |
| Matrix Rows (`OUTPUT`, idle `HIGH`) | `22`, `23`, `24` | `C3`–`A3`, `A#3`–`G4`, `G#4`–`E5` |
| Matrix Columns (`INPUT_PULLUP`) | `30`–`38` | 9 columns × 3 rows = 27 named pushbuttons |
| `piezoA` (Lead) | `8` | Primary `tone()` output |
| `piezoB` (Harmony) | `9` | Secondary `tone()` output |
| USB Serial | `0`, `1` | `115200` baud |

## Features

- **27 named keys (`C3`–`D5`):** Non-blocking matrix scan with edge detection and `PROGMEM` song tables.
- **Harmony modes (`h`):** Cycles `piezoB` relative to `piezoA`:
  - `0`: Octave down (`hz / 2`)
  - `1`: Fifth (`hz * 1.5`)
  - `2`: Unison (`hz`)
- **Built-in Serial sequencer:**
  - `t` — *Twinkle, Twinkle, Little Star*
  - `a` — *Airtel Phonk* (synth riff)
  - `i` — *We Wish You a Merry Christmas*
  - `s` — Stop playback
  - `h` — Cycle harmony mode
  - Note names (e.g., `C4`, `F#4`, `Bb3`) — Trigger a single key directly
- **No external libraries required:** Uses built-in AVR/Arduino APIs (`<avr/pgmspace.h>`, `tone()`, `noTone()`, `Serial`).

## Files

- `sketch.ino` — Matrix scanner, dual-piezo harmony logic, Serial parser, and non-blocking song sequencer.
- `diagram.json` — Wokwi layout with the Mega, dual buzzers, and 27 labeled pushbuttons (`keyC3`–`keyD5`).

## Running in Wokwi

1. Open [the Wokwi project](https://wokwi.com/projects/484105547481877505).
2. Start the simulation and open the **Serial Monitor** at `115200` baud.
3. Click any labeled key or send `t`, `a`, `i`, `s`, or `h`.

## Notes & Limitations

- On stock AVR Mega timers, `tone()` manages hardware timer allocation across pins, so simultaneous dual-piezo chords can hand off or alternate depending on timing.
- For true multi-key chords on physical switches without ghosting, add 1N4148 diodes in series with the matrix switches.
