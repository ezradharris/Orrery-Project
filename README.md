# Orrery Puzzle Controller

Escape room puzzle controller for a mechanical orrery puzzle box. Built on Adafruit KB2040 (RP2040).

## Hardware

| Pin | Function |
|-----|----------|
| GPIO0/1 | I2C0 (Wire) → Day Dial encoder (AS5600) + FRAM (0x50) |
| GPIO2 | Software I2C SDA → Crank encoder (AS5600) |
| GPIO3-9 | Solenoids 1-7 (via 2N2222) |
| GPIO10 | Laser (via 2N2222) |
| GPIO11 | Button (pull-up, active low) |
| GPIO12 | Software I2C SCL → Crank encoder (AS5600) |
| GPIO18 | Motor AIN1 (TB6612FNG) |
| GPIO19 | Motor AIN2 (TB6612FNG) |
| GPIO20 | Motor encoder A (GA12-N20) |
| GPIO26 | Smoke machine (via 2N2222) |
| GPIO27 | Motor PWM (TB6612FNG) |
| GPIO28/29 | Bluetooth HC-08 (Serial1 @ 9600) |

### I2C Architecture

The two AS5600 encoders share address 0x36, so they need separate buses:
- **Dial encoder**: Hardware I2C0 (Wire) on GPIO 0/1, shared with FRAM
- **Crank encoder**: Software bit-bang I2C (SoftAS5600) on GPIO 2/12

Note: GPIO 0/1 are I2C0-only pins on the RP2040. Using Wire1 (I2C1) on these pins will hang.

## Puzzle Flow

```
SEARCHING → DRAWERS_OPEN → PIN_INSERTED → FINALE_ACTIVE → COMPLETE
```

**Date Triggers** (non-sequential - any valid date works):
- 06/22/2005 → Solenoid 1 (Art Nouveau Drawer)
- 04/27/2024 → Solenoid 2 (Berkeley Drawer)
- 06/11/2007 → Solenoid 3 (Pendant Drawer)
- 12/25/2008 → Solenoid 4 (Gondor Drawer)

**Button Trigger** (after all drawers open):
- Activates smoke + laser + motor
- Triggers music box solenoids (5+6) at 3s
- Triggers sun gear solenoid (7) at 5s
- Ends at 8s

## Bluetooth Commands

Connect via HC-08 at 9600 baud or USB Serial at 115200.

| Command | Action |
|---------|--------|
| `help` | Show all commands |
| `status` or `s` | Print dial/crank angles and puzzle phase |
| `reset` | Reset puzzle to initial state |
| `drawer 1-4` | Force trigger a drawer solenoid |
| `smoke` | 3-second smoke + laser test |
| `finale` | Start full finale sequence |
| `on <name>` | Turn output on |
| `off <name>` | Turn output off |
| `pulse <name>` | 200ms pulse |
| `pwm <name> <0-255>` | Set PWM duty cycle |

**Output names:** `sol1` `sol2` `sol3` `sol4` `sol5` `sol6` `sol7` `laser` `smoke` `motor`

## Libraries

| Library | Purpose |
|---------|---------|
| `AS5600` | Magnetic rotary encoder (12-bit, hardware I2C) |
| `SoftAS5600` | AS5600 via bit-bang software I2C (any GPIO pins) |
| `FRAM` | Persistent storage for rotation counts |
| `RotationTracker` | Multi-turn angle tracking with FRAM persistence |
| `HighPowerDriver` | GPIO output control via 2N2222 transistors |
| `TB6612Motor` | TB6612FNG H-bridge driver with encoder feedback |
| `DateEncoder` | Dial/crank angles → date conversion (placeholder) |
| `PuzzleState` | Puzzle state machine |
| `CommandParser` | Bluetooth/Serial command interface |

## Building

```bash
pio run          # Build
pio run -t upload   # Upload to KB2040
pio device monitor  # Serial monitor
```

## Changelog

- **I2C fix**: GPIO 0/1 must use Wire (I2C0), not Wire1 (I2C1) - wrong bus causes hang
- **Button moved**: GPIO 2 → GPIO 11 (built-in button, to be desoldered for external use)
- **Software I2C**: Added SoftAS5600 for crank encoder on GPIO 2/12, freeing all hardware I2C for dial + FRAM
- **Encoder direction fix**: TB6612Motor ISR now counts down when reversing (was only counting up)

## TODO

- [x] Calibrate `DateEncoder` to physical orrery mechanics
- [ ] Tune finale sequence timing
- [ ] Add FRAM persistence for puzzle state (survives power loss)

## Calendar System

Mayan-style calendar with all dates stored as **total days from epoch** (Day 0 = Jan 1, 2000).

| Constant | Value | Meaning |
|----------|-------|---------|
| Days per crank rotation | 45.625 | 1 full crank turn = 45.625 days |
| Days per month | 20 | Each month (uinal) = 20 days |
| Months per year | 19 | 19 months per year |
| Days per year | 380 | 19 × 20 |
| Cranks per year | 8.33 | 380 / 45.625 |
| Dial rotations per crank | 2.28 | 45.625 / 20 |

**Inputs:**
- **Crank** (AS5600 on HW I2C0) → coarse date (each rotation = 45.625 days)
- **Dial** (AS5600 on SW I2C) → day within 20-day month (motor-driven indicator)

**Target dates (Gregorian → days from epoch):**
- 06/22/2005 → Day 2000 → Art Nouveau drawer
- 04/27/2024 → Day 8884 → Berkeley drawer
- 06/11/2007 → Day 2719 → Pendant drawer
- 12/25/2008 → Day 3282 → Gondor drawer


Inner ring is 18
outer ring is 20