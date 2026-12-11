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
| Flipper servo | TD-8135MG (3-wire hobby servo) | Lifter / flipper, position controlled |
| 2 × motor driver | DRV8871 | #1 left, #2 right |
| Microcontroller | ESP32 DevKit (ESP-WROOM-32) | Controller board |
| 5 V supply | XL4016 #1 adjustable buck converter, **set to 5.0 V** | ESP32 VIN only |
| Servo supply | XL4016 #2 adjustable buck converter, **set to 7.4 V** | Flipper servo only |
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
| Second XL4016 buck converter | Servo supply (7.4 V) |

**Check before use:** the power switch is rated 12 V DC, but a full 4S pack is 16.8 V. A DC switch run above its voltage rating can arc when switched off under load. Look for one rated at least 24 V DC.

## Wiring

### Power

![Power wiring](docs/wiring-power.svg)

### Signals

![Signal wiring](docs/wiring-signal.svg)

### Pin map

| Function | IN1 | IN2 |
|---|---|---|
| Left drive (DRV8871 #1) | GPIO 25 | GPIO 26 |
| Right drive (DRV8871 #2) | GPIO 32 | GPIO 33 |

| Other | GPIO |
|---|---|
| Flipper servo signal | 18 |
| Robot status LED | 22 |
| Bluetooth status LED | 23 |

- The DRV8871 has built-in pull-downs on IN1/IN2, so the wheels coast while the ESP32 boots or resets. No external resistors needed.
- The DRV8871 has no logic supply pin: it runs from VM (battery). Its logic inputs accept 3.3 V.
- Share GND between the ESP32, both drivers, both bucks and the servo.
- **Set each XL4016 with a multimeter before connecting anything to it:** #1 to 5.0 V (ESP32 VIN), #2 to 7.4 V (servo red wire). They are adjustable and may ship set much higher.
- Never power the servo from the ESP32's 5 V or straight from the battery. A stalled servo can pull 3 A or more, which is why it has its own buck.
- Each LED: GPIO → resistor → LED → GND.
- 1000 µF capacitor (rated ≥ 25 V): across VM / GND at the driver power input, short leads, observe polarity. Use the second one at the servo buck output.
- 0.1 µF ceramic capacitor: soldered across the two terminals of each wheel motor to cut electrical noise (you need 2).
- Wheel motors are 12 V on a 4S pack: the firmware caps drive PWM at `DRIVE_MAX` = 182/255 (≈ 12 V at full charge).
- DRV8871 current: about 3.6 A peak, and the board's ILIM resistor sets the limit (about 2 A on Adafruit-style boards). Check your board. If a wheel motor's stall current is higher, the driver limits it (less pushing power) or shuts down to protect itself.

## Controls

| Input | Action |
|---|---|
| Left stick | Arcade drive: up/down = forward/back, left/right = turn |
| RB (hold) | Flipper arm up; release = back to rest |
| A (press) | Auto flip: arm up for 0.5 s, then back to rest |
| DevKit **BOOT** button, hold 2 s | Forget the paired controller and accept a new one |

## LEDs

| LED | Blinking | Solid |
|---|---|---|
| Bluetooth (GPIO 23) | Waiting for controller | Controller connected |
| Robot (GPIO 22) | Idle / fail-safe, motors off | Driving enabled |

## Safety behaviour

- **Fail-safe:** if no controller data arrives for 1 s, or the controller disconnects, both wheel drivers coast at once. The servo is sent to its rest angle for 0.5 s, then its pulses stop (worst case about 1.5 s; rule limit is 2 s). Everything resumes as soon as the controller is back.
- **Safe boot:** motor outputs and servo pulses are off before anything else runs. The servo gets no signal until the controller connects, then moves to rest.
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
| `motorHandle.ino` | `setMotor()` / `setServo()` / `allOff()`: the only code that touches motor and servo pins |
| `movement.ino` | `arcadeDrive()` mixing |
| `padControl.ino` | Stick deadzone, `analogStick()` |
| `buttonControl.ino` | Flipper: RB hold, A auto flip |

### Tuning

All tunables are at the top of `controller.ino`:

| Constant | Default | Meaning |
|---|---|---|
| `FAILSAFE_MS` | 1000 | Stop after this long without controller data |
| `DEADZONE` | 50 | Stick deadzone (stick range about ±512) |
| `DRIVE_MAX` | 182 | Wheel PWM cap, 0–255 (≈ 12 V from a full 4S pack) |
| `SERVO_REST_US` | 1000 | Servo pulse (µs) for arm down. Placeholder: tune on the bench |
| `SERVO_UP_US` | 2000 | Servo pulse (µs) for arm up. Keep it short of any hard stop or the servo stalls and heats |
| `FLIP_MS` | 500 | Auto flip: how long the arm is commanded up |
| `SERVO_RELEASE_MS` | 500 | After link loss: hold rest this long, then stop pulses |
| `FORGET_HOLD_MS` | 2000 | BOOT hold time to forget the controller |

If a motor runs the wrong way, change its `dir` from `1` to `-1` in the pin map. If the arm moves the wrong way, swap the `SERVO_REST_US` and `SERVO_UP_US` values.

To find the servo angles safely: start with the arm horn **off** the servo, try values between 1000 and 2000 µs, then fit the horn at rest and widen the range in small steps (the servo may accept about 500–2500 µs).

## Bench test

Wheels off the ground, flipper arm locked or detached:

1. Power on with the controller off: motors off, servo limp, both LEDs blinking.
2. Connect the controller: sticks neutral means no movement. The servo moves to rest.
3. Drive directions correct (fix with `dir`).
4. RB and A flip work as expected. The arm must not stall (buzz) at either end.
5. **Fail-safe:** turn the controller off while driving with RB held. Wheels must stop and the arm return to rest, all in under 2 s; time it. Then check what the servo does once pulses stop (limp or holds).
6. Hold the stick at full forward without moving it for 3 s. If the wheels stop, the controller only sends data on change and the fail-safe needs rework.
7. Reset the ESP32 while motors run: outputs must go off.
8. Master Power Switch cuts all power.

## Known limitations

- No soft start / ramping on drive. The servo moves at full speed.
- PWM runs at the default ~1 kHz, so the motors may whine.
