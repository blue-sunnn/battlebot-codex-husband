// Analog sticks.

int stick(int v) {
  if (abs(v) < DEADZONE) return 0;
  return constrain(v * 255 / 512, -255, 255);
}

void analogStick() {
  int y = -stick(active->axisY());  // stick up is negative
  int x = stick(active->axisX());
  arcadeDrive(y, x);
}
