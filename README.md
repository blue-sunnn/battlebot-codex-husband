# BattleBot firmware

Firmware for a 1.5 kg combat robot built for **Robot Battle Arena 2026** (16–17 Dec 2026).
The robot is driven with an Xbox One controller over Bluetooth and has two drive motors plus a lifter/flipper arm.

> **Status:** compiles, not yet bench-tested on the robot. Run the [bench test](#bench-test) before trusting it.

## Hardware

### Bought

| Part | Model | Use |
|---|---|---|
| Battery | Li-Po 4S 1100 mAh 140C (14.8 V, 16.8 V full) | Main power |
| 2 × wheel motor | 25GA-370, 12 V, 400 RPM | Left and right drive |
| Flipper motor | 37JGB-555, 12 V, 60 RPM | Lifter / flipper (mechanical hard stop, no limit switches) |
| 3 × motor driver | BTS7960 | #1 left, #2 right, #3 flipper |
| Microcontroller | ESP32 DevKit (ESP-WROOM-32) | Controller board |
| 5 V supply | XL4016 adjustable buck converter, **set to 5.0 V** | ESP32 VIN and BTS7960 logic VCC |
| Master Power Switch | DC switch, 20 A (rated 12 V, see note) | Cuts battery + |
| Wire | 14 AWG and 18 AWG | 14 AWG battery and driver power, 18 AWG motor leads |
| Connector | XT60 | Battery connector |
| Terminals | SPL-102 lever connectors | Power distribution / joins |
| Capacitors | 1000 µF and 0.1 µF | Supply smoothing and motor noise (see wiring notes) |
| Wheels | Rubber wheel covers | Drive |
| Screws | M2–M5 kit | Assembly |
| Remote | Xbox One controller with Bluetooth (model 1708 or newer) | Control |
| 2 × LED | | Robot status, Bluetooth status |

### Still needed

| Part | Use |
|---|---|
| 2 × LED resistor, about 220–330 Ω (check your LEDs) | One in series with each LED |
| 3 × 10 kΩ resistor | Pull-down from each EN pin to GND |

**Check before use:** the power switch is rated 12 V DC, but a full 4S pack is 16.8 V. A DC switch run above its voltage rating can arc when switched off under load. Look for one rated at least 24 V DC.

## Wiring

### Power

![Power wiring](docs/wiring-power.svg)

### Signals

![Signal wiring](docs/wiring-signal.svg)

### Pin map

| Function | RPWM | LPWM | EN (R_EN + L_EN tied) |
|---|---|---|---|
| Left drive | GPIO 25 | GPIO 26 | GPIO 27 |
| Right drive | GPIO 32 | GPIO 33 | GPIO 13 |
| Lifter | GPIO 18 | GPIO 19 | GPIO 21 |

| LED | GPIO |
|---|---|
| Robot status | 22 |
| Bluetooth status | 23 |

- Put a **10 kΩ pull-down** from each EN pin to GND so the drivers stay off while the ESP32 boots or resets.
- Share GND between the ESP32 and all BTS7960 modules.
- Power the ESP32 (VIN) and each BTS7960 VCC from the XL4016 buck converter, not straight from the 4S battery.
- **Set the XL4016 output to 5.0 V with a multimeter before connecting anything to it.** It is adjustable and may ship set much higher, which would destroy the ESP32.
- Each LED: GPIO → resistor → LED → GND.
- 1000 µF capacitor (rated ≥ 25 V): across B+ / B− at the driver power input, short leads, observe polarity. Use the second one on the other side of the bus or at the 5 V supply output.
- 0.1 µF ceramic capacitor: soldered across the two terminals of each motor to cut electrical noise (you need 3).
- Wheel motors are 12 V on a 4S pack: the firmware caps drive PWM at `DRIVE_MAX` = 182/255 (≈ 12 V at full charge). The flipper gets full voltage.
- Check that your BTS7960 modules accept 3.3 V logic from the ESP32 before full power (not yet verified).

## Controls

| Input | Action |
|---|---|
| Left stick | Arcade drive: up/down = forward/back, left/right = turn |
| RB (hold) | Lifter up (stops after 0.8 s; release and press again to continue) |
| LB (hold) | Lifter down (same limit) |
| A (press) | Auto flip: up, short pause, back down |
| DevKit **BOOT** button, hold 2 s | Forget the paired controller and accept a new one |

## LEDs

| LED | Blinking | Solid |
|---|---|---|
| Bluetooth (GPIO 23) | Waiting for controller | Controller connected |
| Robot (GPIO 22) | Idle / fail-safe, motors off | Driving enabled |

## Safety behaviour

- **Fail-safe:** if no controller data arrives for 1 s, or the controller disconnects, all three drivers are switched off (rule limit is 2 s). Driving resumes as soon as the controller is back.
- **Safe boot:** motor outputs are switched off before anything else runs.
- **One controller only:** the first controller that pairs is remembered and others are refused. Hold BOOT for 2 s (any time after power-on) to pair a different one. Don't hold BOOT while powering on or resetting: that puts the ESP32 into flash mode.
- **Weapon arming:** done mechanically with the lifter lock; there is no arming step in firmware.

## Building and flashing

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **Settings → Additional boards manager URLs**, add:
   ```
   https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json
   ```
3. In **Boards Manager**, install **esp32_bluepad32** (developed against 4.0.4).
4. Open `controller/controller.ino`.
5. Select board **ESP32 Dev Module** (from the esp32_bluepad32 package) and your serial port.
6. Upload. Serial monitor runs at 115200 baud.

First pairing: put the controller in pairing mode (hold the pair button on top until the Xbox logo flashes fast). It connects and is remembered.

## Code layout

All code is in `controller/`, one Arduino sketch split into tabs:

| File | Contents |
|---|---|
| `controller.ino` | Tunables, pin map, shared state, `setup()`, `loop()` with fail-safe and LEDs |
| `bluetooth.ino` | Connect/disconnect, first-paired-only, BOOT-button forget |
| `motorHandle.ino` | `setMotor()` / `allOff()`: the only code that touches motor pins |
| `movement.ino` | `arcadeDrive()` mixing |
| `padControl.ino` | Stick deadzone, `analogStick()` |
| `buttonControl.ino` | Lifter: RB/LB manual, A auto flip |

### Tuning

All tunables are at the top of `controller.ino`:

| Constant | Default | Meaning |
|---|---|---|
| `FAILSAFE_MS` | 1000 | Stop after this long without controller data |
| `DEADZONE` | 50 | Stick deadzone (stick range about ±512) |
| `DRIVE_MAX` | 182 | Wheel PWM cap, 0–255 (≈ 12 V from a full 4S pack) |
| `LIFT_SPEED` | 255 | Lifter power, 0–255 |
| `LIFT_MAX_HOLD_MS` | 800 | Manual RB/LB drive stops after this long in one direction; release to drive again |
| `FLIP_UP_MS` / `FLIP_HOLD_MS` / `FLIP_DOWN_MS` | 300 / 200 / 300 | Auto flip timing |
| `FORGET_HOLD_MS` | 2000 | BOOT hold time to forget the controller |

If a motor runs the wrong way, change its `dir` from `1` to `-1` in the pin map.

## Bench test

Wheels off the ground, lifter locked or detached:

1. Power on with the controller off: motors off, both LEDs blinking.
2. Connect the controller: sticks neutral means no movement.
3. Drive directions correct (fix with `dir`).
4. RB, LB and A flip work as expected.
5. **Fail-safe:** turn the controller off while driving. Everything must stop in under 2 s; time it.
6. Hold the stick at full forward without moving it for 3 s. If the wheels stop, the controller only sends data on change and the fail-safe needs rework.
7. Reset the ESP32 while motors run: outputs must go off.
8. Master Power Switch cuts all power.

## Known limitations

- The flipper motor (12 V) runs at full 4S voltage, so it is overvolted up to 40 %; watch its temperature and gearbox.
- No soft start / ramping on drive or lifter.
- PWM runs at the default ~1 kHz, so the motors may whine.
