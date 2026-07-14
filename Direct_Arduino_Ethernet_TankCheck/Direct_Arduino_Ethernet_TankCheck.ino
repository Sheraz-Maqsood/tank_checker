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

unsigned long lastReadTime = 0;

void setup() {
  Serial.begin(9600);

  for (uint8_t i = 0; i < totalProbes; i++) {
    pinMode(probePins[i], INPUT_PULLUP);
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
  String tankLevel = "";

  for (uint8_t i = 0; i < totalProbes; i++) {
    tankLevel += digitalRead(probePins[i]);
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
