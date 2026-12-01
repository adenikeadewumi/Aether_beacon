
/*
  AETHER BEACON V0.3
  RECEIVER / GATEWAY FIRMWARE

  Hardware:
  - NodeMCU ESP8266
  - AI Thinker RA-01 LoRa (SX1278)

  Frequency: 433 MHz
*/

#include <SPI.h>
#include <LoRa.h>
#include <stdlib.h>
#include <string.h>

// ---------------- PIN CONFIGURATION ----------------

#define LORA_SS    D2
#define LORA_RST   D0
#define LORA_DIO0  D1

// ---------------- PROJECT SETTINGS ----------------

#define DEVICE_ID "AETHER-001"

#define LORA_FREQUENCY 433E6

#define DUPLICATE_CACHE_SIZE 10

// ---------------- MESSAGE STATISTICS ----------------

unsigned long receivedCount = 0;
unsigned long duplicateCount = 0;
unsigned long invalidCount = 0;

uint32_t seenMessages[DUPLICATE_CACHE_SIZE];

uint8_t cacheIndex = 0;

// ---------------------------------------------------
// CHECK WHETHER A VALUE IS NUMERIC
// ---------------------------------------------------

bool isNumeric(const char *value) {

  if (value == nullptr || *value == '\0') {

    return false;

  }

  char *endPointer;

  strtod(value, &endPointer);

  return endPointer != value && *endPointer == '\0';

}

// ---------------------------------------------------
// CHECK FOR DUPLICATE MESSAGE
// ---------------------------------------------------

bool isDuplicate(uint32_t messageID) {

  for (int i = 0; i < DUPLICATE_CACHE_SIZE; i++) {

    if (seenMessages[i] == messageID) {

      return true;

    }

  }

  return false;

}

// ---------------------------------------------------
// STORE MESSAGE ID
// ---------------------------------------------------

void rememberMessage(uint32_t messageID) {

  seenMessages[cacheIndex] = messageID;

  cacheIndex++;

  if (cacheIndex >= DUPLICATE_CACHE_SIZE) {

    cacheIndex = 0;

  }

}

// ---------------------------------------------------
// SEND ACKNOWLEDGEMENT
// ---------------------------------------------------

bool sendACK(uint32_t messageID) {

  char ackPacket[80];

  snprintf(
    ackPacket,
    sizeof(ackPacket),
    "ACK,%s,%lu",
    DEVICE_ID,
    (unsigned long)messageID
  );

  LoRa.beginPacket();

  LoRa.print(ackPacket);

  int result = LoRa.endPacket();

  if (result == 1) {

  Serial.print("ACK transmitted: ");
  Serial.println(ackPacket);

  return true;

} else {

  Serial.println("ERROR: ACK transmission failed.");

  return false;

}

}

// ---------------------------------------------------
// PROCESS INCOMING SOS MESSAGE
// ---------------------------------------------------

void processSOS(char *packet) {

  char messageType[8];
  char device[20];
  char idString[20];
  char status[12];
  char latitudeString[24];
  char longitudeString[24];
  char timestamp[24];

  int fields = sscanf(
    packet,
    "%7[^,],%19[^,],%19[^,],%11[^,],%23[^,],%23[^,],%23s",
    messageType,
    device,
    idString,
    status,
    latitudeString,
    longitudeString,
    timestamp
  );

  // Check packet structure

  if (fields != 7) {

    invalidCount++;

    Serial.println("INVALID: Incorrect packet structure.");

    return;

  }

  // Validate message type and device

  if (
    strcmp(messageType, "SOS") != 0 ||
    strcmp(device, DEVICE_ID) != 0
  ) {

    invalidCount++;

    Serial.println("INVALID: Unknown message or device.");

    return;

  }

  // Validate message ID

  char *endPointer;

  unsigned long parsedID = strtoul(idString, &endPointer, 10);

  if (
    endPointer == idString ||
    *endPointer != '\0'
  ) {

    invalidCount++;

    Serial.println("INVALID: Message ID.");

    return;

  }

  uint32_t messageID = (uint32_t)parsedID;

  // Validate GPS status

  if (
    strcmp(status, "FIX") != 0 &&
    strcmp(status, "NOFIX") != 0
  ) {

    invalidCount++;

    Serial.println("INVALID: GPS status.");

    return;

  }

  // Validate coordinates

  if (
    !isNumeric(latitudeString) ||
    !isNumeric(longitudeString)
  ) {

    invalidCount++;

    Serial.println("INVALID: GPS coordinates.");

    return;

  }

  double latitude = atof(latitudeString);
  double longitude = atof(longitudeString);

  if (
    latitude < -90.0 ||
    latitude > 90.0 ||
    longitude < -180.0 ||
    longitude > 180.0
  ) {

    invalidCount++;

    Serial.println("INVALID: Coordinate range.");

    return;

  }

  // ---------------- DUPLICATE DETECTION ----------------

  bool duplicate = isDuplicate(messageID);

  Serial.println();
  Serial.println("================================");
  Serial.println("       INCOMING SOS");
  Serial.println("================================");

  if (duplicate) {

    duplicateCount++;

    Serial.println("DUPLICATE MESSAGE");

    Serial.println("Message already processed.");

  } else {

    receivedCount++;

    rememberMessage(messageID);

    Serial.println("NEW EMERGENCY MESSAGE");

  }

  Serial.print("Device: ");
  Serial.println(device);

  Serial.print("Message ID: ");
  Serial.println(messageID);

  Serial.print("GPS status: ");
  Serial.println(status);

  Serial.print("Latitude: ");
  Serial.println(latitude, 6);

  Serial.print("Longitude: ");
  Serial.println(longitude, 6);

  Serial.print("Timestamp (GPS UTC): ");
  Serial.println(timestamp);

  Serial.println("--------------------------------");

  Serial.print("New messages: ");
  Serial.println(receivedCount);

  Serial.print("Duplicates: ");
  Serial.println(duplicateCount);

  Serial.print("Invalid packets: ");
  Serial.println(invalidCount);

  // ACK both new and duplicate valid messages

  bool ackSuccess = sendACK(messageID);

  // Send structured data to the Python dashboard
Serial.print("DASHBOARD,SOS,");

Serial.print(duplicate ? "DUPLICATE" : "NEW");
Serial.print(",");

Serial.print(device);
Serial.print(",");

Serial.print(messageID);
Serial.print(",");

Serial.print(status);
Serial.print(",");

Serial.print(latitude, 6);
Serial.print(",");

Serial.print(longitude, 6);
Serial.print(",");

Serial.print(timestamp);
Serial.print(",");

Serial.print(ackSuccess ? "ACK_OK" : "ACK_FAILED");
Serial.print(",");

Serial.print(receivedCount);
Serial.print(",");

Serial.print(duplicateCount);
Serial.print(",");

Serial.println(invalidCount);

  Serial.println("================================");

}

// ---------------------------------------------------
// SETUP
// ---------------------------------------------------

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("       AETHER GATEWAY V0.3");
  Serial.println("           RECEIVER");
  Serial.println("================================");

  // Clear duplicate cache

  for (int i = 0; i < DUPLICATE_CACHE_SIZE; i++) {

    seenMessages[i] = 0;

  }

  // Initialize LoRa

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

  Serial.println("Gateway ready.");

  Serial.println("Waiting for SOS messages...");

}

// ---------------------------------------------------
// MAIN LOOP
// ---------------------------------------------------

void loop() {

  int packetSize = LoRa.parsePacket();

  if (packetSize) {

    char incomingPacket[180];

    int index = 0;

    bool tooLong = false;

    while (LoRa.available()) {

      char incoming = (char)LoRa.read();

      if (index < (int)sizeof(incomingPacket) - 1) {

        incomingPacket[index++] = incoming;

      } else {

        tooLong = true;

      }

    }

    incomingPacket[index] = '\0';

    if (tooLong) {

      invalidCount++;

      Serial.println("INVALID: Packet too long.");

    } else {

      Serial.print("Raw packet: ");
      Serial.println(incomingPacket);

      processSOS(incomingPacket);

    }

  }

  yield();

}
