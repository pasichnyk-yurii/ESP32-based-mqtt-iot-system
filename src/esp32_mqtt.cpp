/**
 * @file esp32_mqtt.cpp
 * @brief ESP32-based IoT system using Wi-Fi and MQTT.
 * @details Provides remote LED control, telemetry publishing,
 * device status monitoring and automatic reconnection.
 * @author Yurii Pasichnyk
 * @version 1.0
 */

#include <WiFi.h>
#include <PubSubClient.h>

const char* WIFI_SSID = "Wokwi-GUEST"; ///< Wi-Fi network name.
const char* MQTT_HOST = "test.mosquitto.org"; ///< MQTT broker address.
const uint16_t MQTT_PORT = 1883; ///< MQTT broker port.
const char* STUDENT_CODE = "PASICHNYK"; ///< Student identifier.
const int LED_PIN = 18; ///< GPIO pin connected to the LED.
const uint32_t TELEMETRY_PERIOD_MS = 3000; ///< Telemetry interval in milliseconds.

WiFiClient network; ///< Wi-Fi network client.
PubSubClient mqtt(network); ///< MQTT client.

String topicTelemetry; ///< Telemetry topic.
String topicCmd; ///< Command topic.
String topicLed; ///< LED state topic.
String topicStatus; ///< Device status topic.

bool ledOn = false; ///< Current LED state.
uint32_t seq = 0; ///< Telemetry sequence number.
uint32_t lastTelemetry = 0; ///< Last telemetry timestamp.
uint32_t lastReconnect = 0; ///< Last MQTT reconnection timestamp.

/**
 * @brief Processes incoming MQTT messages.
 * @details Validates ON and OFF commands, updates the LED
 * state and publishes the result.
 * @param topic MQTT topic of the received message.
 * @param payload Received message data.
 * @param len Length of the message in bytes.
 */
void onMessage(char* topic, byte* payload, unsigned int len) {
  if (String(topic) != topicCmd) return;

  String cmd;
  for (unsigned int i = 0; i < len; i++)
    cmd += (char)payload[i];

  cmd.trim();
  cmd.toUpperCase();

  if (cmd != "ON" && cmd != "OFF") {
    Serial.println("UNKNOWN_CMD (use ON or OFF)");
    return;
  }

  ledOn = (cmd == "ON");
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);

  mqtt.publish(topicLed.c_str(), ledOn ? "ON" : "OFF", true);

  Serial.printf("RECEIVED %s: LED=%s\n", topic,
                ledOn ? "ON" : "OFF");
}

/**
 * @brief Establishes a Wi-Fi connection.
 * @details Attempts to connect to the configured wireless
 * network with a timeout of 8000 milliseconds.
 */
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.println("Connecting WiFi...");
  WiFi.begin(WIFI_SSID, "", 6);

  uint32_t start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 8000) {
    delay(200);
  }

  Serial.println(WiFi.status() == WL_CONNECTED ?
                 "WiFi connected" : "WiFi failed");
}

/**
 * @brief Establishes a connection to the MQTT broker.
 * @details Subscribes to the command topic and publishes
 * the current device status and LED state.
 */
void connectMQTT() {
  String clientId = String("esp32-") + STUDENT_CODE;

  bool ok = mqtt.connect(clientId.c_str(),
                         topicStatus.c_str(), 0, true, "offline");

  if (!ok) {
    Serial.printf("MQTT failed, state=%d\n", mqtt.state());
    return;
  }

  if (!mqtt.subscribe(topicCmd.c_str())) {
    Serial.println("Subscribe failed");
  }

  mqtt.publish(topicStatus.c_str(), "online", true);
  mqtt.publish(topicLed.c_str(), ledOn ? "ON" : "OFF", true);

  Serial.println("MQTT connected; subscribed to cmd");
}

/**
 * @brief Publishes device telemetry in JSON format.
 * @details Includes the sequence number, uptime, Wi-Fi
 * signal strength, available heap memory and LED state.
 */
void publishTelemetry() {
  char payload[180];

  snprintf(payload, sizeof(payload),
           "{\"seq\":%lu,\"uptime_s\":%lu,\"rssi_dbm\":%d,"
           "\"free_heap\":%lu,\"led\":\"%s\"}",
           (unsigned long)++seq,
           (unsigned long)(millis() / 1000),
           WiFi.RSSI(),
           (unsigned long)ESP.getFreeHeap(),
           ledOn ? "ON" : "OFF");

  if (mqtt.publish(topicTelemetry.c_str(), payload)) {
    Serial.printf("PUBLISH %s\n", payload);
  } else {
    Serial.println("PUBLISH_FAILED");
  }
}

/**
 * @brief Reads commands from the serial interface.
 * @details Accepts ON and OFF commands and publishes
 * them to the MQTT command topic.
 */
void readSerialCommand() {
  static String line;

  while (Serial.available()) {
    char c = (char)Serial.read();

    if (c == '\n' || c == '\r') {
      line.trim();
      line.toUpperCase();

      if (line == "ON" || line == "OFF") {
        if (!mqtt.publish(topicCmd.c_str(), line.c_str())) {
          Serial.println("CMD_PUBLISH_FAILED");
        }
      } else if (line.length()) {
        Serial.println("Type ON or OFF");
      }

      line = "";
    } else if (line.length() < 16) {
      line += c;
    }
  }
}

/**
 * @brief Initializes the ESP32 IoT system.
 * @details Configures the serial interface, LED pin,
 * MQTT topics, broker settings and Wi-Fi connection.
 */
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  String base = String("edu/iot/lab4/") + STUDENT_CODE;

  topicTelemetry = base + "/telemetry";
  topicCmd = base + "/cmd";
  topicLed = base + "/led/state";
  topicStatus = base + "/status";

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(256);

  connectWiFi();
}

/**
 * @brief Executes the main program cycle.
 * @details Maintains Wi-Fi and MQTT connections,
 * processes incoming messages and serial commands,
 * and periodically publishes telemetry.
 */
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    delay(500);
    return;
  }

  if (!mqtt.connected()) {
    if (millis() - lastReconnect >= 3000) {
      lastReconnect = millis();
      connectMQTT();
    }

    delay(20);
    return;
  }

  mqtt.loop();
  readSerialCommand();

  if (millis() - lastTelemetry >= TELEMETRY_PERIOD_MS) {
    lastTelemetry = millis();
    publishTelemetry();
  }

  delay(10);
}