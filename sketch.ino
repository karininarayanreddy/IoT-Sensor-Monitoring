
#include "DHTesp.h"
#include <WiFi.h>
#include <PubSubClient.h>

// =====================================================
// TASK 03 - NETWORK CONNECTED SENSOR
// ESP32 + DHT22 + MQTT + OFFLINE BUFFERING
// =====================================================

// ---------------- HARDWARE ----------------

#define DHT_PIN 15

// ---------------- WIFI ----------------

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ---------------- MQTT ----------------

const char* MQTT_SERVER = "broker.hivemq.com";
const int MQTT_PORT = 1883;

const char* MQTT_TOPIC = "task03/esp32/dht22/8f3a21";

// ---------------- TIMING ----------------

const unsigned long SENSOR_INTERVAL = 2000;
const unsigned long WIFI_RETRY_INTERVAL = 10000;
const unsigned long MQTT_RETRY_INTERVAL = 5000;

// FINAL MODE: No simulated outage.

const unsigned long TEST_OUTAGE_DURATION_MS = 0;

// ---------------- OFFLINE BUFFER ----------------

const int BUFFER_SIZE = 20;

char readingBuffer[BUFFER_SIZE][128];

int bufferHead = 0;
int bufferTail = 0;
int bufferCount = 0;

unsigned long droppedReadings = 0;

// ---------------- OBJECTS ----------------

DHTesp dhtSensor;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ---------------- TIMERS ----------------

unsigned long lastSensorReading = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;

// ---------------- STATUS FLAGS ----------------

bool wifiWasConnected = false;
bool outageMessageShown = false;

// =====================================================
// 1. OFFLINE BUFFER MANAGEMENT
// =====================================================

void enqueueReading(const char* payload) {

  // Discard oldest reading if buffer is full.

  if (bufferCount >= BUFFER_SIZE) {

    bufferTail = (bufferTail + 1) % BUFFER_SIZE;
    bufferCount--;

    droppedReadings++;

    Serial.println("Buffer full! Oldest reading discarded.");
  }

  // Store new reading.

  snprintf(
    readingBuffer[bufferHead],
    sizeof(readingBuffer[bufferHead]),
    "%s",
    payload
  );

  bufferHead = (bufferHead + 1) % BUFFER_SIZE;
  bufferCount++;

  Serial.print("Reading buffered. Queue size: ");
  Serial.println(bufferCount);
}

// =====================================================
// 2. MQTT BUFFER TRANSMISSION
// =====================================================

void publishBufferedReadings() {

  if (!mqttClient.connected()) {
    return;
  }

  if (bufferCount == 0) {
    return;
  }

  // Publish one queued reading at a time.

  const char* payload = readingBuffer[bufferTail];

  if (mqttClient.publish(MQTT_TOPIC, payload)) {

    Serial.println("MQTT DELIVERED:");

    Serial.println(payload);

    bufferTail = (bufferTail + 1) % BUFFER_SIZE;
    bufferCount--;

    Serial.print("Remaining buffer: ");
    Serial.println(bufferCount);

  } else {

    Serial.println("MQTT delivery failed.");
    Serial.println("Reading retained in buffer.");
  }
}

// =====================================================
// 3. WIFI MANAGEMENT AND RECONNECTION
// =====================================================

void maintainWiFi(unsigned long currentTime) {

  if (WiFi.status() == WL_CONNECTED) {

    if (!wifiWasConnected) {

      wifiWasConnected = true;

      Serial.println();
      Serial.println("WIFI CONNECTED!");

      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
    }

    return;
  }

  // Detect connection loss.

  if (wifiWasConnected) {

    wifiWasConnected = false;

    Serial.println("WiFi connection lost!");

    mqttClient.disconnect();
  }

  // Retry WiFi connection periodically.

  if (currentTime - lastWiFiAttempt >=
      WIFI_RETRY_INTERVAL) {

    lastWiFiAttempt = currentTime;

    Serial.println("Attempting WiFi reconnection...");

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
  }
}

// =====================================================
// 4. MQTT CONNECTION AND RECONNECTION
// =====================================================

void maintainMQTT(unsigned long currentTime) {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  // Optional simulated outage for testing.

  if (TEST_OUTAGE_DURATION_MS > 0 &&
      currentTime < TEST_OUTAGE_DURATION_MS) {

    if (!outageMessageShown) {

      Serial.println("SIMULATED MQTT OUTAGE ACTIVE");
      Serial.println("Offline buffering enabled.");

      outageMessageShown = true;
    }

    return;
  }

  // Reconnect to MQTT broker when disconnected.

  if (!mqttClient.connected()) {

    if (currentTime - lastMQTTAttempt >=
        MQTT_RETRY_INTERVAL) {

      lastMQTTAttempt = currentTime;

      Serial.println("Connecting to HiveMQ...");

      char clientId[40];

      snprintf(
        clientId,
        sizeof(clientId),
        "Karini_Task03_%llX",
        (unsigned long long)ESP.getEfuseMac()
      );

      if (mqttClient.connect(clientId)) {

        Serial.println("MQTT CONNECTED!");

      } else {

        Serial.print("MQTT CONNECTION FAILED. State: ");

        Serial.println(mqttClient.state());
      }
    }
  }
}

// =====================================================
// 5. SENSOR READING
// =====================================================

void readSensor(unsigned long currentTime) {

  TempAndHumidity data =
    dhtSensor.getTempAndHumidity();

  if (isnan(data.temperature) ||
      isnan(data.humidity)) {

    Serial.println("Sensor reading failed!");

    return;
  }

  char payload[128];

  // Generate JSON sensor payload.

  snprintf(
    payload,
    sizeof(payload),
    "{\"temperature_c\":%.2f,"
    "\"humidity_percent\":%.2f,"
    "\"uptime_ms\":%lu}",
    data.temperature,
    data.humidity,
    currentTime
  );

  Serial.println();
  Serial.println("New Sensor Reading:");

  Serial.print("Temperature: ");
  Serial.print(data.temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(data.humidity);
  Serial.println(" %");

  // Buffer every valid sensor reading first.

  enqueueReading(payload);
}

// =====================================================
// 6. SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  Serial.println();
  Serial.println("====================================");
  Serial.println(" TASK 03: IOT SENSOR MONITORING");
  Serial.println("====================================");

  // Initialize DHT22.

  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  Serial.println("DHT22 initialized.");

  // Initialize WiFi.

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  Serial.println("Starting WiFi connection...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

  lastWiFiAttempt = millis();

  // Configure MQTT.

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setKeepAlive(30);
  mqttClient.setSocketTimeout(3);
  mqttClient.setBufferSize(256);

  Serial.println("MQTT configuration completed.");
  Serial.println("Offline buffering enabled.");
  Serial.println("Normal operation mode enabled.");
}

// =====================================================
// 7. MAIN LOOP - NON-BLOCKING OPERATION
// =====================================================

void loop() {

  unsigned long currentTime = millis();

  // 1. Maintain WiFi connection.

  maintainWiFi(currentTime);

  // 2. Maintain MQTT connection.

  maintainMQTT(currentTime);

  // 3. Keep MQTT communication active.

  if (mqttClient.connected()) {

    mqttClient.loop();
  }

  // 4. Read sensor at fixed intervals.

  if (currentTime - lastSensorReading >=
      SENSOR_INTERVAL) {

    lastSensorReading = currentTime;

    readSensor(currentTime);
  }

  // 5. Deliver buffered readings when connected.

  publishBufferedReadings();
}
