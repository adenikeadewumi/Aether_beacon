# Aether Beacon

**A GPS-enabled emergency alert and communication system using LoRa, embedded systems and a Python monitoring dashboard.**

## Project Overview

Aether Beacon is an embedded emergency alert prototype designed to transmit SOS messages containing location information over long-range radio communication.

The system combines GPS-based location tracking, LoRa wireless communication and a Python monitoring dashboard to provide a way to send, receive and monitor emergency alerts without relying on conventional internet connectivity for communication between the transmitter and gateway.

When the emergency button is activated, the transmitter obtains the available GPS information and sends an SOS packet through a LoRa module. A receiver gateway processes the incoming message, validates its contents, checks for duplicates and sends an acknowledgement to the transmitter.

The gateway also forwards the received information to a Python-based dashboard through a serial connection. The dashboard displays emergency alerts, GPS coordinates, timestamps, acknowledgement status and message statistics.

The project explores the integration of embedded systems, wireless communication, GPS technology and software interfaces for emergency response applications.

## System Architecture

The system consists of three main components:

1. **Emergency Transmitter:** Detects button activation, obtains GPS information and transmits SOS messages over LoRa.
2. **Receiver Gateway:** Receives and validates SOS messages, identifies duplicates, sends acknowledgements and forwards structured data to the dashboard.
3. **Monitoring Dashboard:** Receives gateway data over USB serial and displays emergency alerts and location information.

### Communication Flow

```text
       EMERGENCY TRANSMITTER
  ┌──────────────────────────────┐
  │ ESP8266 NodeMCU              │
  │ NEO-6M GPS                   │
  │ Emergency Push Button        │
  │ RA-01 LoRa Module            │
  └──────────────┬───────────────┘
                 │
                 │ 433 MHz LoRa
                 │ SOS Message
                 ▼
          RECEIVER GATEWAY
  ┌──────────────────────────────┐
  │ ESP8266 NodeMCU              │
  │ RA-01 LoRa Module            │
  │ Packet Validation            │
  │ Duplicate Detection          │
  │ Acknowledgement Generation   │
  └──────────────┬───────────────┘
                 │
          USB Serial Connection
                 │
                 ▼
         PYTHON DASHBOARD
  ┌──────────────────────────────┐
  │ Streamlit                    │
  │ PySerial                     │
  │ Emergency Alert Monitoring   │
  │ GPS Location Display         │
  │ Message History and Statistics│
  └──────────────────────────────┘
```

## Hardware Components

| Component | Purpose |
|---|---|
| ESP8266 NodeMCU | Main microcontroller for the transmitter and receiver |
| NEO-6M GPS module | Obtains geographical coordinates and GPS timestamps |
| AI Thinker RA-01 (SX1278) | LoRa wireless communication |
| Emergency push button | Triggers SOS message transmission |
| 433 MHz antenna | Supports LoRa communication |
| USB-to-serial connection | Connects the gateway to the monitoring computer |

## Software and Technologies

- Arduino C/C++ for embedded firmware
- Python for dashboard development
- Streamlit for the graphical monitoring interface
- PySerial for serial communication
- TinyGPS++ for GPS data processing
- SPI and LoRa libraries for wireless communication

## How It Works

### 1. Emergency Detection and Transmission

The transmitter monitors an emergency push button. When activated, it prepares an SOS message containing:

- Device identifier
- Unique message ID
- GPS status
- Latitude and longitude
- GPS timestamp

The message is transmitted through the RA-01 LoRa module at 433 MHz.

The transmitter uses acknowledgement-based communication, waiting for a matching acknowledgement from the receiver. The firmware supports multiple transmission attempts when an acknowledgement is not received within the configured timeout.

### 2. Message Reception and Validation

The gateway continuously monitors incoming LoRa packets.

Before processing a message, it checks:

- Whether the packet follows the expected SOS structure.
- Whether the message type and device identifier are valid.
- Whether the message ID is numeric.
- Whether the GPS status is either FIX or NOFIX.
- Whether the coordinates are numeric and within valid geographical ranges.

Invalid packets are rejected and counted.

### 3. Duplicate Message Detection

To prevent repeated processing of the same emergency message, the receiver maintains a rolling cache of the ten most recently processed message IDs.

When a valid packet arrives, its ID is compared with the stored IDs.

The gateway distinguishes between:
- New emergency messages.
- Previously processed messages.
- Invalid packets.

Both new and duplicate valid messages receive an acknowledgement, allowing the transmitter to confirm that the gateway received the message.

### 4. Dashboard Integration

After processing a message, the gateway sends structured data through its USB serial connection to the Python dashboard.

The dashboard provides:
- Live emergency alert monitoring.
- New and duplicate message identification.
- GPS coordinates and GPS status.
- Timestamp information.
- Acknowledgement status.
- Message statistics.
- Recent emergency message history.
- Map links for messages with valid GPS coordinates.

The dashboard maintains a session history of recent messages.

## Message Protocol

### SOS Message

The transmitter sends messages in the following format:

```text
SOS,device,id,status,latitude,longitude,timestamp
```

Example:

```text
SOS,AETHER-001,5300860,FIX,7.499477,4.521542,20261129T181657Z
```

### Acknowledgement Message

The gateway responds using:

```text
ACK,AETHER-001,messageID
```

### Dashboard Message

The gateway also generates structured serial messages:

```text
DASHBOARD,SOS,type,device,id,status,latitude,longitude,timestamp,ack_status,new_count,duplicate_count,invalid_count
```

This format allows the Python application to interpret incoming messages and update the dashboard.

## Testing and Implementation

The project was tested through communication between the LoRa transmitter and receiver, followed by integration with the Python dashboard.

The integration test demonstrated:

- Successful LoRa initialisation at 433 MHz.
- Reception and validation of SOS messages.
- Extraction of GPS coordinates and timestamps.
- Generation and transmission of acknowledgements.
- Classification of received messages as new or duplicate.
- Serial communication between the gateway and Python dashboard.
- Display of received emergency information through the dashboard.

A successful dashboard test recorded a new emergency message with GPS FIX status and successful acknowledgement transmission.

## Current Limitations

- GPS reception depends on satellite visibility. Indoor environments may produce a NOFIX status.
- The duplicate detection cache is stored in RAM and is cleared when the gateway restarts.
- The monitoring dashboard requires a connected computer to receive and display gateway messages.
- The prototype has not yet been validated through large-scale field testing.
- The system is an experimental emergency communication prototype and is not a certified emergency response service.

## Future Improvements

- Develop a compact, portable transmitter enclosure.
- Improve power management and battery life.
- Introduce persistent message storage.
- Conduct range and reliability tests under different environmental conditions.
- Develop a standalone monitoring interface that does not require a laptop.
- Explore integration with emergency response networks and location-based notification services.

## Project Demonstration

A demonstration of the project is available on LinkedIn:

**[View Aether Beacon demonstration on LinkedIn](ADD_LINKEDIN_POST_URL_HERE)**

The demonstration shows the project implementation and testing.

## Project Status

**Prototype developed and tested.**

Aether Beacon demonstrates the integration of GPS, LoRa-based wireless communication, embedded firmware and a Python monitoring interface for an emergency alert application.
