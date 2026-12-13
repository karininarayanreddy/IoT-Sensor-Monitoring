# IoT-Based Environmental Monitoring System

## Project Overview

This project implements an IoT-based environmental monitoring system using an ESP32 microcontroller and a DHT22 temperature and humidity sensor.

The system collects environmental readings at regular intervals, establishes a Wi-Fi connection, and publishes sensor data to an MQTT broker using the HiveMQ public broker.

A key feature of this project is **offline data buffering and automatic reconnection**. When MQTT communication becomes unavailable, sensor readings are temporarily stored in a buffer. Once the connection is restored, the stored readings are automatically transmitted to the broker.

The project is developed and tested using the Wokwi ESP32 simulation environment.

## Hardware and Components

- ESP32 DevKit V1
- DHT22 Temperature and Humidity Sensor
- Wokwi simulation environment

## Software and Technologies

- Embedded C++ (Arduino framework)
- Wi-Fi connectivity
- MQTT communication
- HiveMQ Public MQTT Broker
- DHTesp sensor library
- PubSubClient MQTT library
- Wokwi IoT Simulator

## System Architecture

1. The DHT22 sensor measures temperature and humidity.
2. The ESP32 reads sensor values at fixed intervals.
3. The ESP32 connects to Wi-Fi.
4. MQTT communication is established with the HiveMQ broker.
5. Sensor readings are formatted into JSON payloads.
6. The payloads are published to the configured MQTT topic.
7. If MQTT communication becomes unavailable, readings are stored in an offline buffer.
8. Once MQTT connectivity is restored, buffered readings are automatically published.

## Key Features

### 1. Environmental Monitoring
- Periodic temperature and humidity measurement.
- Sensor readings displayed through the Serial Monitor.

### 2. Wi-Fi Connectivity
- ESP32 connects to the Wokwi guest Wi-Fi network.
- Connection status and IP address are monitored.
- Automatic reconnection is supported.

### 3. MQTT Communication
- Connects to the HiveMQ public MQTT broker.
- Publishes sensor data using JSON-formatted messages.
- Maintains MQTT communication through the client loop.

### 4. Offline Data Buffering
- Stores sensor readings when MQTT communication is unavailable.
- Uses a fixed-size circular buffer.
- Prevents new readings from being lost immediately during temporary outages.
- Discards the oldest reading if the buffer reaches capacity.

### 5. Automatic Reconnection and Recovery
- Periodically attempts to reconnect to the MQTT broker.
- Automatically resumes data transmission after reconnection.
- Delivers buffered readings in sequence until the queue is empty.

## Example MQTT Payload

```json
{
  "temperature_c": 24.00,
  "humidity_percent": 40.00,
  "uptime_ms": 4000
}
```

The uptime value varies according to the simulation runtime.

## Testing and Validation

The following operations were tested in Wokwi:

| Test | Observed Result |
|---|---|
| Wi-Fi connection | Successful |
| MQTT broker connection | Successful |
| Sensor readings | Successful |
| JSON data publishing | Successful |
| Offline buffering | Successful |
| MQTT reconnection | Successful |
| Buffered data delivery | Successful |

During the offline recovery test, sensor readings accumulated in the buffer while MQTT communication was unavailable. After reconnection, the stored messages were successfully delivered, and the remaining buffer count decreased to zero.

## Project Files

- `sketch.ino` – Main ESP32 program.
- `diagram.json` – Wokwi circuit configuration.
- `libraries.txt` – Required external libraries.
- `README.md` – Project documentation.

## Simulation

Developed and tested using Wokwi.

[Open the Wokwi Simulation](https://wokwi.com/projects/483081088386896897)

## Future Improvements

- Integration with a real physical ESP32 and DHT22 setup.
- Live sensor visualization through an IoT dashboard.
- Persistent data storage for power-loss recovery.
- Integration with cloud-based monitoring platforms.

## Author

Sree Karini Reddy K.

Electronics and Communication Engineering

**Project:** IoT-Based Environmental Monitoring System
