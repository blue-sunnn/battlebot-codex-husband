// Pairing and connection handling (Bluepad32).

void onConnected(ControllerPtr ctl) {
  if (active) return;  // already have one, ignore any other
  active = ctl;
  lastDataMs = millis();
  if (!paired) {  // first controller ever: remember it, close pairing
    paired = true;
    prefs.putBool("paired", true);
    BP32.enableNewBluetoothConnections(false);
  }
  Serial.printf("Controller connected: %s\n", ctl->getModelName().c_str());
}

void onDisconnected(ControllerPtr ctl) {
  if (ctl != active) return;
  active = nullptr;
  allOff();
  Serial.println("Controller disconnected");
}

void forgetController() {
  allOff();
  if (active) active->disconnect();
  BP32.forgetBluetoothKeys();
  paired = false;
  prefs.putBool("paired", false);
  BP32.enableNewBluetoothConnections(true);
  Serial.println("Paired controller forgotten, pairing open");
}

// Holding BOOT for FORGET_HOLD_MS (any time after boot) forgets the controller.
// Not checked at power-on: holding BOOT during reset puts the ESP32 in flash mode.
void checkForgetButton() {
  static uint32_t pressedSince = 0;
  if (digitalRead(BOOT_BTN) == HIGH) { pressedSince = 0; return; }
  if (pressedSince == 0) pressedSince = millis();
  else if (millis() - pressedSince >= FORGET_HOLD_MS) {
    forgetController();
    pressedSince = 0;
    while (digitalRead(BOOT_BTN) == LOW) delay(10);
  }
}
