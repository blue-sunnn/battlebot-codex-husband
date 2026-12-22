// Drive mixing: arcade (y = forward/back, x = turn), both -255..255.

// Output is scaled so full stick = DRIVE_MAX (about 12 V).
// Holding RB ("boost") lifts the cap to 255 = full battery voltage.
void arcadeDrive(int y, int x) {
  int cap = active->r1() ? 255 : DRIVE_MAX;
  setMotor(LEFT, constrain(y + x, -255, 255) * cap / 255);
  setMotor(RIGHT, constrain(y - x, -255, 255) * cap / 255);
}
