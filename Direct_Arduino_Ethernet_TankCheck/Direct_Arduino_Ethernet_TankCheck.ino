#include <SPI.h>
#include <Ethernet.h>
#include <SD.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 10, 222);

EthernetServer server(80);
File webFile;

const uint8_t ethernetCsPin = 10;
const uint8_t sdCsPin = 4;

// Give the Uno, shield, and power supply time to stabilize after power-on.
const unsigned long ethernetStartupDelayMs = 3000UL;
const unsigned long ethernetHealthCheckMs = 2000UL;
const unsigned long ethernetRetryMs = 10000UL;
const unsigned long w5100OneTimeRetryMs = 30000UL;
const unsigned long sdRetryMs = 10000UL;

bool sdReady = false;
bool ethernetHasServedClient = false;
bool w5100OneTimeRetryDone = false;
bool linkWasOff = false;
unsigned long lastEthernetAttempt = 0;
unsigned long lastEthernetCheck = 0;
unsigned long lastSdAttempt = 0;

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

void startEthernet() {
  // The SD card and Ethernet controller share SPI. Keep SD deselected
  // whenever the Ethernet controller is initialized.
  digitalWrite(sdCsPin, HIGH);
  Ethernet.init(ethernetCsPin);
  Ethernet.begin(mac, ip);
  server.begin();

  lastEthernetAttempt = millis();
  lastEthernetCheck = lastEthernetAttempt;

  Serial.print(F("Ethernet initialized at: "));
  Serial.println(Ethernet.localIP());

  switch (Ethernet.hardwareStatus()) {
    case EthernetW5100:
      Serial.println(F("Ethernet hardware: W5100"));
      Serial.println(F("W5100 manages cable reconnection internally."));
      break;
    case EthernetW5200:
      Serial.println(F("Ethernet hardware: W5200"));
      break;
    case EthernetW5500:
      Serial.println(F("Ethernet hardware: W5500"));
      break;
    default:
      Serial.println(F("Ethernet hardware not detected; retrying automatically."));
      break;
  }
}

void startSdCard() {
  // Keep Ethernet deselected while SD.begin() configures the card.
  digitalWrite(ethernetCsPin, HIGH);
  lastSdAttempt = millis();
  sdReady = SD.begin(sdCsPin);

  if (sdReady) {
    Serial.println(F("SD card initialized."));
  } else {
    Serial.println(F("SD card initialization failed; retrying automatically."));
  }
}

void maintainEthernetConnection() {
  unsigned long now = millis();
  if (now - lastEthernetCheck < ethernetHealthCheckMs) {
    return;
  }
  lastEthernetCheck = now;

  digitalWrite(sdCsPin, HIGH);
  EthernetHardwareStatus hardware = Ethernet.hardwareStatus();
  EthernetLinkStatus link = Ethernet.linkStatus();

  if (hardware == EthernetNoHardware &&
      now - lastEthernetAttempt >= ethernetRetryMs) {
    Serial.println(F("Ethernet controller missing; retrying..."));
    startEthernet();
    return;
  }

  // W5200/W5500 can report the physical cable state. Do not repeatedly reset
  // while unplugged; reinitialize the server once when the link returns.
  if (link == LinkOFF) {
    linkWasOff = true;
    return;
  }

  if (link == LinkON && linkWasOff) {
    linkWasOff = false;
    Serial.println(F("Ethernet link restored; restarting server..."));
    startEthernet();
    return;
  }

  // A W5100 cannot report link state. Give it one extra soft initialization
  // after startup if no client has reached the server, then leave it stable.
  if (hardware == EthernetW5100 &&
      !ethernetHasServedClient &&
      !w5100OneTimeRetryDone &&
      now - lastEthernetAttempt >= w5100OneTimeRetryMs) {
    w5100OneTimeRetryDone = true;
    Serial.println(F("One-time W5100 startup recovery..."));
    startEthernet();
  }
}

void maintainSdCard() {
  if (!sdReady && millis() - lastSdAttempt >= sdRetryMs) {
    startSdCard();
  }
}

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < totalProbes; i++) {
#if USE_INTERNAL_PULLUPS
    pinMode(probePins[i], INPUT_PULLUP);
#else
    pinMode(probePins[i], INPUT);
#endif
  }

  pinMode(ethernetCsPin, OUTPUT);
  pinMode(sdCsPin, OUTPUT);
  digitalWrite(ethernetCsPin, HIGH);
  digitalWrite(sdCsPin, HIGH);

  Serial.println(F("Waiting for Ethernet shield power to stabilize..."));
  delay(ethernetStartupDelayMs);

  // Preserve the original, previously working SPI initialization order.
  startSdCard();
  startEthernet();
}

void loop() {
  maintainEthernetConnection();
  maintainSdCard();

  EthernetClient client = server.available();
  if (!client) {
    return;
  }

  ethernetHasServedClient = true;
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
  request.reserve(96);
  unsigned long start = millis();

  while (millis() - start < 1000) {
    while (client.available()) {
      char c = client.read();
      if (c == '\n') {
        request.trim();
        return request;
      }
      if (request.length() < 120) {
        request += c;
      }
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
  if (!sdReady) {
    client.println(F("HTTP/1.1 503 Service Unavailable"));
    client.println(F("Content-Type: text/plain"));
    client.println(F("Retry-After: 10"));
    client.println(F("Connection: close"));
    client.println();
    client.println(F("SD card is not ready. The Arduino will retry automatically."));
    return;
  }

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
