# Project 1 – Smart Occupancy Monitoring and Access Control System

Arduino Uno sketch for Tinkercad: `occupancy_monitor.ino`.

## Circuit wiring

| Component | Arduino pin | Notes |
|-----------|-------------|-------|
| LCD RS | 12 | 16x2 LCD in 4-bit mode |
| LCD E | 11 | |
| LCD D4 / D5 / D6 / D7 | 5 / 4 / 3 / 2 | |
| LCD RW | GND | write-only |
| LCD VSS / VDD | GND / 5V | |
| LCD V0 | 10k potentiometer wiper | contrast (or 1k–2k resistor to GND) |
| LCD A / K | 5V via 220 Ω / GND | backlight |
| Entry button | 7 | one leg to 5V, other leg to pin 7 and a 10k resistor to GND (pull-down) |
| Exit button | 8 | same as entry button |
| Green LED | 9 | anode → 220 Ω → pin 9, cathode → GND |
| Red LED | 10 | anode → 220 Ω → pin 10, cathode → GND |

## How it works

- `OccupancyRecord` (struct) holds max capacity, current count and statistics. It is allocated with `malloc()` in `setup()`; the program halts with an error if that fails. `destroyOccupancyRecord()` releases it with `free()`.
- Every function that reads or changes occupancy takes an `OccupancyRecord *`.
- `Button` (struct) holds debounce state. `buttonPressed()` uses `millis()` and reports a press only after the input has been stable for 50 ms. The sketch never calls `delay()`.
- The LCD redraws immediately after an event, and also every 500 ms. Statistics print to Serial every 10 s.
- An entry when full or an exit when empty is rejected, counted and reported as `[ERROR]` on the Serial Monitor.

| State | Green | Red | LCD line 2 |
|-------|-------|-----|------------|
| 0 inside / below max | ON | OFF | `Free: N` |
| Max reached / entry attempted when full | OFF | ON | `FULL - No entry` |

## Testing in Tinkercad

1. Start the simulation and open the Serial Monitor (9600 baud).
2. Press Exit with nobody inside → `[ERROR] Exit rejected`.
3. Press Entry 5 times → the count goes to 5/5, the LED switches to red and the LCD shows FULL.
4. Press Entry again → `[ERROR] Entry rejected`; the count stays at 5.
5. Press Exit → the count goes to 4 and the LED switches back to green.

Change `MAX_CAPACITY` at the top of the sketch to use a different limit.
