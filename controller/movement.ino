// Drive mixing: arcade (y = forward/back, x = turn), both -255..255.

// Output is scaled so full stick = DRIVE_MAX.
void arcadeDrive(int y, int x) {
  setMotor(LEFT, constrain(y + x, -255, 255) * DRIVE_MAX / 255);
  setMotor(RIGHT, constrain(y - x, -255, 255) * DRIVE_MAX / 255);
}
