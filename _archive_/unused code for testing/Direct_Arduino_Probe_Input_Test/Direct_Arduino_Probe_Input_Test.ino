// Raw Arduino Uno input test for the 9 tank sensing pins.
// Disconnect the tank probes before testing.
// Connect one short jumper from Arduino GND to one test pin at a time.
// 1 = open/dry, 0 = connected to GND/wet.

const uint8_t probePins[] = { 2, 3, 5, 6, 7, 8, 9, A0, A1 };
const char *probeNames[] = {
  "D2", "D3", "D5", "D6", "D7", "D8", "D9", "A0", "A1"
};
const uint8_t totalProbes = sizeof(probePins) / sizeof(probePins[0]);

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < totalProbes; i++) {
    pinMode(probePins[i], INPUT_PULLUP);
  }

  Serial.println(F("Arduino raw probe input test"));
  Serial.println(F("1 = open/dry, 0 = jumper connected to Arduino GND"));
  Serial.println(F("Test one pin at a time: D2 D3 D5 D6 D7 D8 D9 A0 A1"));
}

void loop() {
  uint8_t groundedCount = 0;

  for (uint8_t i = 0; i < totalProbes; i++) {
    uint8_t state = digitalRead(probePins[i]);

    Serial.print(probeNames[i]);
    Serial.print('=');
    Serial.print(state);

    if (state == LOW) {
      groundedCount++;
    }

    if (i < totalProbes - 1) {
      Serial.print(F("  "));
    }
  }

  Serial.print(F("  | grounded="));
  Serial.println(groundedCount);
  delay(500);
}
