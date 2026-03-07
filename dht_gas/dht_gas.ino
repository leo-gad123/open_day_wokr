#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "DHT.h"

// ================= WIFI =================
const char* WIFI_SSID = "Mango_F315E3";
const char* WIFI_PASSWORD = "5HB84387CR";

// ================= FIREBASE =================
const char* FIREBASE_HOST = "https://home-d9fb3-default-rtdb.firebaseio.com";

// ================= PINS =================
#define GAS_SENSOR 34
#define DHTPIN 15
#define DHTTYPE DHT11
#define FAN_RELAY 23

DHT dht(DHTPIN, DHTTYPE);

// ================= QUEUE =================
QueueHandle_t sensorQueue;

typedef struct {
  int gasValue;
  float temperature;
  float humidity;
  String gasStatus;
} SensorData;

String lastFanState = "";

// ----------------- FIREBASE PUT -----------------

int firebasePut(String path, String value) {

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url = String(FIREBASE_HOST) + "/" + path + ".json";

  http.begin(client, url);

  int code = http.PUT(value);

  http.end();

  return code;
}

// ----------------- FIREBASE GET -----------------

String firebaseGet(String path) {

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url = String(FIREBASE_HOST) + "/" + path + ".json";

  http.begin(client, url);

  int code = http.GET();

  String result = "";

  if (code > 0) {
    result = http.getString();
  }

  http.end();

  return result;
}

// ----------------- WIFI -----------------

void connectWiFi() {

  Serial.print("Connecting WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.println(WiFi.localIP());
}

// ================= WIFI WATCHDOG =================

void TaskWiFiWatchdog(void *pvParameters) {

  while (true) {

    if (WiFi.status() != WL_CONNECTED) {

      Serial.println("WiFi Lost. Reconnecting...");

      connectWiFi();
    }

    vTaskDelay(10000 / portTICK_PERIOD_MS);
  }
}

// ================= SENSOR TASK =================

void TaskSensor(void *pvParameters) {

  SensorData data;

  while (true) {

    int gasValue = analogRead(GAS_SENSOR);

    Serial.print("Gas Analog Value: ");
    Serial.println(gasValue);

    String gasStatus;

    if (gasValue < 1000) gasStatus = "SAFE";
    else if (gasValue < 2000) gasStatus = "WARNING";
    else gasStatus = "DANGER";

    Serial.println("Gas Status: " + gasStatus);

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (!isnan(temperature) && !isnan(humidity)) {

      Serial.print("Temperature: ");
      Serial.println(temperature);

      Serial.print("Humidity: ");
      Serial.println(humidity);

      data.temperature = temperature;
      data.humidity = humidity;

    } else {

      Serial.println("Failed to read DHT!");

      data.temperature = -1;
      data.humidity = -1;
    }

    data.gasValue = gasValue;
    data.gasStatus = gasStatus;

    xQueueSend(sensorQueue, &data, portMAX_DELAY);

    Serial.println("-----------------------------");

    vTaskDelay(5000 / portTICK_PERIOD_MS);
  }
}

// ================= FIREBASE TASK =================

void TaskFirebase(void *pvParameters) {

  SensorData received;

  while (true) {

    if (xQueueReceive(sensorQueue, &received, portMAX_DELAY)) {

      firebasePut("gas/value", String(received.gasValue));
      firebasePut("gas/status", "\"" + received.gasStatus + "\"");

      if (received.temperature != -1 && received.humidity != -1) {

        firebasePut("temperature", String(received.temperature));
        firebasePut("humidity", String(received.humidity));
      }
    }

    // ================= FAN CONTROL =================

    String fanState = firebaseGet("fan");

    fanState.replace("\"", "");
    fanState.trim();

    if (fanState != lastFanState) {

      if (fanState == "ON") {

        digitalWrite(FAN_RELAY, HIGH);
        Serial.println("Fan ON");

      } else {

        digitalWrite(FAN_RELAY, LOW);
        Serial.println("Fan OFF");
      }

      lastFanState = fanState;
    }

    vTaskDelay(2000 / portTICK_PERIOD_MS);
  }
}

// ----------------- SETUP -----------------

void setup() {

  Serial.begin(115200);

  pinMode(GAS_SENSOR, INPUT);
  pinMode(FAN_RELAY, OUTPUT);

  digitalWrite(FAN_RELAY, LOW);

  dht.begin();

  connectWiFi();

  firebasePut("device_status", "\"ONLINE\"");

  sensorQueue = xQueueCreate(5, sizeof(SensorData));

  xTaskCreatePinnedToCore(
    TaskWiFiWatchdog,
    "WiFiWatchdog",
    4000,
    NULL,
    1,
    NULL,
    0
  );

  xTaskCreatePinnedToCore(
    TaskSensor,
    "SensorTask",
    5000,
    NULL,
    1,
    NULL,
    1
  );

  xTaskCreatePinnedToCore(
    TaskFirebase,
    "FirebaseTask",
    6000,
    NULL,
    1,
    NULL,
    1
  );
}

void loop() {}