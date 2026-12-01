
/*
  AETHER BEACON V0.3
  TRANSMITTER FIRMWARE

  Hardware:
  - NodeMCU ESP8266
  - NEO-6M GPS
  - AI Thinker RA-01 LoRa (SX1278)
  - SOS Push Button

  Frequency: 433 MHz
*/

#include <SPI.h>
#include <LoRa.h>
#include <TinyGPS++.h>
#include <SoftwareSerial.h>

// ---------------- PIN CONFIGURATION ----------------

#define LORA_SS    D2
#define LORA_RST   D0
#define LORA_DIO0  D1

#define GPS_RX     D4
#define SOS_BUTTON D3

// ---------------- PROJECT SETTINGS ----------------

#define DEVICE_ID "AETHER-001"

#define LORA_FREQUENCY 433E6

#define ACK_TIMEOUT 2500
#define MAX_RETRIES 3
#define DEBOUNCE_TIME 50

// ---------------- GPS CONFIGURATION ----------------

// GPS TX connects to NodeMCU D4.
// GPS RX is not connected.

SoftwareSerial gpsSerial(GPS_RX, -1);
TinyGPSPlus gps;

// ---------------- BUTTON VARIABLES ----------------

bool lastRawButtonState = HIGH;
bool stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;

// ---------------- MESSAGE VARIABLES ----------------

uint32_t messageCounter = 0;

// ---------------------------------------------------
// READ GPS DATA
// ---------------------------------------------------

void readGPS() {

  while (gpsSerial.available()) {

    gps.encode(gpsSerial.read());

  }

}

// ---------------------------------------------------
// CREATE TIMESTAMP
// ---------------------------------------------------

void getTimestamp(char *timestamp, size_t length) {

  if (gps.date.isValid() && gps.time.isValid()) {

    snprintf(
      timestamp,
      length,
      "%04d%02d%02dT%02d%02d%02dZ",
      gps.date.year(),
      gps.date.month(),
      gps.date.day(),
      gps.time.hour(),
      gps.time.minute(),
      gps.time.second()
    );

  } else {

    snprintf(timestamp, length, "UNKNOWN");

  }

}

// ---------------------------------------------------
// GENERATE MESSAGE ID
// ---------------------------------------------------

uint32_t generateMessageID() {

  messageCounter++;

  return (ESP.getChipId() ^ millis() ^ messageCounter);

}

// ---------------------------------------------------
// CHECK FOR ACKNOWLEDGEMENT
// ---------------------------------------------------

bool waitForACK(uint32_t messageID) {

  unsigned long startTime = millis();

  String expectedACK =
    "ACK," + String(DEVICE_ID) + "," + String(messageID);

  while (millis() - startTime < ACK_TIMEOUT) {

    readGPS();

    int packetSize = LoRa.parsePacket();

    if (packetSize) {

      String receivedACK = "";

      while (LoRa.available()) {

        receivedACK += (char)LoRa.read();

      }

      receivedACK.trim();

      Serial.print("Received: ");
      Serial.println(receivedACK);

      if (receivedACK == expectedACK) {

        Serial.println("ACK VERIFIED!");
        return true;

      }

    }

    yield();

  }

  return false;

}

// ---------------------------------------------------
// SEND SOS MESSAGE
// ---------------------------------------------------

void sendSOS() {

  Serial.println();
  Serial.println("==============================");
  Serial.println("       EMERGENCY SOS");
  Serial.println("==============================");

  // Update GPS before generating packet

  unsigned long gpsReadStart = millis();

  while (millis() - gpsReadStart < 200) {

    readGPS();
    yield();

  }

  uint32_t messageID = generateMessageID();

  bool gpsFix =
    gps.location.isValid() &&
    gps.location.age() < 5000;

  double latitude = 0.0;
  double longitude = 0.0;

  if (gpsFix) {

    latitude = gps.location.lat();
    longitude = gps.location.lng();

  }

  char timestamp[24];

  getTimestamp(timestamp, sizeof(timestamp));

  char packet[160];

  snprintf(
    packet,
    sizeof(packet),
    "SOS,%s,%lu,%s,%.6f,%.6f,%s",
    DEVICE_ID,
    (unsigned long)messageID,
    gpsFix ? "FIX" : "NOFIX",
    latitude,
    longitude,
    timestamp
  );

  Serial.print("Message ID: ");
  Serial.println(messageID);

  Serial.print("GPS status: ");
  Serial.println(gpsFix ? "VALID FIX" : "NO GPS FIX");

  Serial.print("Latitude: ");
  Serial.println(latitude, 6);

  Serial.print("Longitude: ");
  Serial.println(longitude, 6);

  Serial.print("Timestamp: ");
  Serial.println(timestamp);

  Serial.print("SOS packet: ");
  Serial.println(packet);

  // ---------------- TRANSMISSION ----------------

  for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {

    Serial.println();
    Serial.print("Transmission attempt ");
    Serial.print(attempt);
    Serial.print("/");
    Serial.println(MAX_RETRIES);

    LoRa.beginPacket();

    LoRa.print(packet);

    int result = LoRa.endPacket();

    if (result == 0) {

      Serial.println("LoRa transmission failed.");

      continue;

    }

    Serial.println("SOS transmitted successfully.");

    // Wait for matching acknowledgement

    if (waitForACK(messageID)) {

      Serial.println();
      Serial.println("EMERGENCY MESSAGE DELIVERED!");
      Serial.println("Gateway acknowledgement received.");

      return;

    }

    Serial.println("ACK not received.");

    if (attempt < MAX_RETRIES) {

      Serial.println("Retrying in 500 ms...");

      delay(500);

    }

  }

  Serial.println();
  Serial.println("WARNING: ACK NOT RECEIVED.");
  Serial.println("All transmission attempts exhausted.");

  Serial.println("==============================");

}

// ---------------------------------------------------
// BUTTON DETECTION WITH DEBOUNCING
// ---------------------------------------------------

void checkSOSButton() {

  bool reading = digitalRead(SOS_BUTTON);

  if (reading != lastRawButtonState) {

    lastDebounceTime = millis();

    lastRawButtonState = reading;

  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_TIME) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      // Button pressed

      if (stableButtonState == LOW) {

        sendSOS();

      }

    }

  }

}

// ---------------------------------------------------
// SETUP
// ---------------------------------------------------

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("     AETHER BEACON V0.3");
  Serial.println("         TRANSMITTER");
  Serial.println("================================");

  // GPS initialization

  gpsSerial.begin(9600);

  Serial.println("GPS serial initialized.");

  // Push button initialization

  pinMode(SOS_BUTTON, INPUT_PULLUP);

  Serial.println("SOS button initialized.");

  // LoRa initialization

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQUENCY)) {

    Serial.println("ERROR: LoRa initialization failed!");

    while (true) {

      delay(1000);

    }

  }

  LoRa.setSyncWord(0x12);
  LoRa.enableCrc();

  Serial.println("LoRa initialized successfully.");
  Serial.println("Frequency: 433 MHz");

  Serial.println();
  Serial.println("AETHER BEACON READY.");
  Serial.println("Waiting for emergency button...");
}

// ---------------------------------------------------
// MAIN LOOP
// ---------------------------------------------------

void loop() {

  readGPS();

  checkSOSButton();

  yield();

}
