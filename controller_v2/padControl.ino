// Analog sticks.

int stick(int v) {
  if (abs(v) < DEADZONE) return 0;
  return constrain(v * 255 / 512, -255, 255);
}

// Left stick: arcade drive. Right stick X: sharp turn of RIGHT_TURN, added to the
// left stick's turn (opposite directions cancel). Inside the deadzone it is ignored.
void analogStick() {
  int y = -stick(active->axisY());  // stick up is negative
  int x = stick(active->axisX());
  int rx = active->axisRX();
  if (abs(rx) >= DEADZONE) x = constrain(x + (rx > 0 ? RIGHT_TURN : -RIGHT_TURN), -255, 255);
  arcadeDrive(y, x);
}
