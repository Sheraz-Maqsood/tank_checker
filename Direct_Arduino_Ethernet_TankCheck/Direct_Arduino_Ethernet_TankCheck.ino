#include <SPI.h>
#include <Ethernet.h>
#include <SD.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 10, 222);

EthernetServer server(80);
File webFile;

// Sensing probe order is bottom to top of the tank.
// The separate base/common graphite rod connects to GND.
// Pins 4 and 10-13 are reserved by the Ethernet shield/SD card.
// Pins 0 and 1 are left free for Serial upload/debugging.
const uint8_t probePins[] = { 2, 3, 5, 6, 7, 8, 9, A0, A1 };
const uint8_t totalProbes = sizeof(probePins) / sizeof(probePins[0]);

// Keep this as 1 for your current wiring: sensing rods to pins, base rod to GND.
// If you later add external 470k-1M pull-up resistors from each pin to 5V,
// change this to 0 before uploading.
#define USE_INTERNAL_PULLUPS 1

// Water level changes slowly, but graphite/water readings can be noisy.
// These settings make the displayed level stable and physically consistent.
const uint8_t wetSamplesNeeded = 1;      // Any LOW hit inside one scan counts as wet.
const uint8_t samplesPerRead = 30;       // More samples catch short wet pulses.
const uint8_t sampleDelayMs = 3;         // 30 * 3 ms = about 90 ms per API read.
const uint8_t dryReadsToClear = 60;      // About 60 good dry API reads before clearing.

bool wetLatch[totalProbes] = { false };
uint8_t dryReadCount[totalProbes] = { 0 };
unsigned long lastReadTime = 0;

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < totalProbes; i++) {
#if USE_INTERNAL_PULLUPS
    pinMode(probePins[i], INPUT_PULLUP);
#else
    pinMode(probePins[i], INPUT);
#endif
  }

  pinMode(10, OUTPUT); // Ethernet chip-select must stay as output on Uno.
  digitalWrite(10, HIGH); // Deselect Ethernet while the SD card starts.

  if (!SD.begin(4)) {
    Serial.println(F("SD card failed to initialize."));
    while (true);
  }
  Serial.println(F("SD card initialized."));

  Ethernet.begin(mac, ip);
  server.begin();

  Serial.print(F("Server is at: "));
  Serial.println(Ethernet.localIP());
}

void loop() {
  EthernetClient client = server.available();
  if (!client) {
    return;
  }

  Serial.println(F("Client connected."));

  String request = readRequestLine(client);

  if (request.indexOf(F("GET /tank-level")) >= 0) {
    serveTankLevel(client);
  } else if (request.indexOf(F("GET /update-distance")) >= 0) {
    // Kept for backward compatibility with older dashboard/ESP tests.
    serveTankLevel(client);
  } else {
    serveHtml(client);
  }

  delay(1);
  client.stop();
  Serial.println(F("Client disconnected."));
}

String readRequestLine(EthernetClient &client) {
  String request = "";
  unsigned long start = millis();

  while (millis() - start < 1000) {
    while (client.available()) {
      char c = client.read();
      if (c == '\n') {
        request.trim();
        return request;
      }
      request += c;
    }
  }

  request.trim();
  return request;
}

String readTankLevelString() {
  uint8_t wetHits[totalProbes] = { 0 };
  String tankLevel = "";
  tankLevel.reserve(totalProbes * 2);

  for (uint8_t sample = 0; sample < samplesPerRead; sample++) {
    for (uint8_t i = 0; i < totalProbes; i++) {
      if (digitalRead(probePins[i]) == LOW && wetHits[i] < 255) {
        wetHits[i]++;
      }
    }
    delay(sampleDelayMs);
  }

  for (uint8_t i = 0; i < totalProbes; i++) {
    if (wetHits[i] >= wetSamplesNeeded) {
      wetLatch[i] = true;
      dryReadCount[i] = 0;
    } else if (dryReadCount[i] < dryReadsToClear) {
      dryReadCount[i]++;
    } else {
      wetLatch[i] = false;
    }
  }

  int8_t highestWetProbe = -1;
  for (uint8_t i = 0; i < totalProbes; i++) {
    if (wetLatch[i]) {
      highestWetProbe = i;
    }
  }

  for (uint8_t i = 0; i < totalProbes; i++) {
    // If a higher probe is wet, lower probes must also be under water.
    tankLevel += (highestWetProbe >= 0 && i <= highestWetProbe) ? '0' : '1';
    if (i < totalProbes - 1) {
      tankLevel += ',';
    }
  }

  lastReadTime = millis();
  return tankLevel;
}

void serveHtml(EthernetClient &client) {
  webFile = SD.open("INDEX.HTM");
  if (!webFile) {
    webFile = SD.open("INDEX~1.HTM");
  }
  if (!webFile) {
    webFile = SD.open("index.htm");
  }

  if (!webFile) {
    Serial.println(F("Failed to open INDEX.HTM"));
    client.println(F("HTTP/1.1 404 Not Found"));
    client.println(F("Connection: close"));
    client.println();
    return;
  }

  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: text/html"));
  client.println(F("Connection: close"));
  client.println();

  while (webFile.available()) {
    client.write(webFile.read());
  }

  webFile.close();
}

void serveTankLevel(EthernetClient &client) {
  String tankLevel = readTankLevelString();

  Serial.print(F("Serving Tank Level: "));
  Serial.println(tankLevel);

  client.println(F("HTTP/1.1 200 OK"));
  client.println(F("Content-Type: application/json"));
  client.println(F("Access-Control-Allow-Origin: *"));
  client.println(F("Connection: close"));
  client.println();

  client.print(F("{\"tank_level\":\""));
  client.print(tankLevel);
  client.print(F("\",\"last_update_millis\":"));
  client.print(lastReadTime);
  client.println(F("}"));
}
