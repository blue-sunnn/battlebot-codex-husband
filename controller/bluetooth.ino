// Pairing and connection handling (Bluepad32).

void onConnected(ControllerPtr ctl) {
  if (active) { ctl->disconnect(); return; }  // already have one, drop any other
  const uint8_t* addr = ctl->getProperties().btaddr;
  if (!paired) {  // first controller ever: remember its address
    memcpy(savedAddr, addr, 6);
    prefs.putBytes("addr", savedAddr, 6);
    paired = true;
  } else if (memcmp(addr, savedAddr, 6) != 0) {  // not our controller
    ctl->disconnect();
    Serial.println("Rejected unknown controller");
    return;
  }
  active = ctl;
  lastDataMs = millis();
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
  prefs.remove("addr");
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
