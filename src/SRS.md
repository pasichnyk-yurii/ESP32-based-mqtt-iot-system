# Software Requirements Specification (SRS)

## 1. Introduction
The ESP32 MQTT IoT System is designed for remote LED control and real-time telemetry monitoring using Wi-Fi and MQTT communication protocols.

## 2. Project Purpose
The purpose of the project is to develop an IoT system that enables remote device control and monitoring through an MQTT broker.

## 3. System Overview
The system consists of an ESP32 microcontroller, an LED, a Wi-Fi connection and an MQTT broker. The ESP32 receives control commands and periodically publishes telemetry data.

## 4. Functional Requirements
- Connect to a Wi-Fi network.
- Establish a connection with the MQTT broker.
- Receive and process ON and OFF commands.
- Control the LED connected to GPIO18.
- Publish telemetry data every 3 seconds.
- Report device connection status.
- Automatically attempt to restore lost connections.

## 5. Non-functional Requirements
- Reliable network communication.
- Efficient use of memory resources.
- Structured and maintainable source code.
- Telemetry data represented in JSON format.

## 6. Hardware Requirements
- ESP32 microcontroller.
- LED and current-limiting resistor.
- Wi-Fi network access.

## 7. Software Requirements
- C++ programming language.
- Arduino framework.
- WiFi and PubSubClient libraries.
- Wokwi simulation environment.
- MQTT broker.
- Doxygen documentation generator.

## 8. Testing and Acceptance Criteria
- Successful Wi-Fi and MQTT connections.
- Correct LED response to ON and OFF commands.
- Periodic publication of valid JSON telemetry.
- Correct reporting of device status.
- Automatic reconnection attempts after connection loss.

## 9. Conclusion
The proposed system provides basic IoT functionality for remote device control and telemetry monitoring using ESP32 and MQTT technologies.