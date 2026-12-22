# BattleBot firmware

ESP32 firmware for a 1.5 kg combat robot with two drive wheels and a flipper arm, driven with an Xbox controller over Bluetooth. Built for **Robot Battle Arena 2026** (16–17 December 2026).

## Folders

| Folder | Contents |
|---|---|
| `controller/` | The robot's firmware |
| `test/` | Small sketches for testing the USB link, motors and servo |
| `docs/` | Wiring diagrams |

## Controls

| Input | Action |
|---|---|
| Left stick | Drive and turn |
| Right stick, left/right | Extra turning; spins in place when the left stick is centred |
| RB, hold | Full motor power |
| RT | Raise the flipper: the harder the press, the higher the arm. Release to lower it |
| BOOT button on the ESP32, hold 2 s | Forget the paired controller |

## Hardware

| Part | Model |
|---|---|
| Controller board | ESP32 DevKit (ESP-WROOM-32) |
| Wheel motors | 2 × 25GA-370, 12 V, 400 RPM |
| Motor drivers | 2 × DRV8871 |
| Flipper servo | TD-8135MG |
| Battery | 4S Li-Po, 1100 mAh (16.8 V full) |
| Power supplies | 2 × XL4016: 5.0 V for the ESP32, 7.4 V for the servo |
| Remote | Xbox One controller with Bluetooth (model 1708 or newer) |

## Wiring

| Signal | GPIO |
|---|---|
| Left motor IN1 / IN2 | 25 / 26 |
| Right motor IN1 / IN2 | 27 / 33 |
| Servo signal | 18 |

Diagrams: [power](docs/wiring-power.svg) and [signals](docs/wiring-signal.svg).

- Set both XL4016 voltages with a multimeter **before** connecting anything to them.
- All parts share one ground.
- Use a power switch rated for at least 24 V DC. The one we bought is rated 12 V, below the battery's 16.8 V.

## Upload

1. In Arduino IDE, add this URL under **Settings → Additional boards manager URLs**:
   ```
   https://raw.githubusercontent.com/ricardoquesada/esp32-arduino-lib-builder/master/bluepad32_files/package_esp32_bluepad32_index.json
   ```
2. In **Boards Manager**, install **esp32_bluepad32** (we used 4.0.4).
3. Open `controller/controller.ino` and select the board **ESP32 Dev Module** from that package.
4. Upload, then put the Xbox controller in pairing mode. The robot remembers the first controller that connects and rejects others.

Speed, servo and deadzone settings are at the top of `controller.ino`.

## Safety

- **Lost connection:** the wheels stop, the arm returns to rest, and the servo signal turns off 0.5 s later. Driving resumes when the controller reconnects.
- **Detection time:** the robot stops once Bluetooth reports the disconnect. That time isn't recorded here, so measure it: the competition limit is 2 s.
- **Flipper lock:** the arm has no arming step in software. Keep the mechanical lock on whenever you aren't using it.
- **Testing:** lift the wheels off the ground first. The `test/` sketches have no wireless control or fail-safe.
