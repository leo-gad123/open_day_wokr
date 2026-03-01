#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WiFiManager.h>
#include "DHT.h"

// ================= FIREBASE =================
const char* FIREBASE_HOST = "https://home-d9fb3-default-rtdb.firebaseio.com";

// ================= PINS =================
#define GAS_SENSOR 34      // ADC pin ESP32
#define DHTPIN 15
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
WiFiManager wm;

// ----------------- FIREBASE FUNCTIONS -----------------
int firebasePut(String path, String value) {
  WiFiClientSecure client;
  client.setInsecure();   // Accept all SSL certificates (for testing)

  HTTPClient http;
  String url = String(FIREBASE_HOST) + "/" + path + ".json";

  http.begin(client, url);
  int code = http.PUT(value);

  if (code > 0) {
    Serial.print("PUT ");
    Serial.print(path);
    Serial.print(" -> ");
    Serial.println(code);
  } else {
    Serial.print("PUT Failed: ");
    Serial.println(http.errorToString(code));
  }

  http.end();
  return code;
}

// ----------------- WIFI SETUP -----------------
void setupWiFi() {
  Serial.println("Starting WiFiManager...");
  wm.setConfigPortalTimeout(180); // 3 min timeout

  bool res = wm.autoConnect("SmartHome_Setup");

  if (!res) {
    Serial.println("Failed to connect. Restarting...");
    delay(3000);
    ESP.restart();
  }

  Serial.println("WiFi Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// ----------------- SETUP -----------------
void setup() {
  Serial.begin(115200);

  pinMode(GAS_SENSOR, INPUT);
  dht.begin();

  setupWiFi();

  // Optional: mark device online
  firebasePut("device_status", "\"ONLINE\"");
}

// ----------------- LOOP -----------------
void loop() {

  // Reconnect WiFi if lost
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi Lost. Reconnecting...");
    wm.autoConnect("SmartHome_Setup");
  }

  // ---------------- GAS SENSOR (MQ-6) ----------------
  int gasValue = analogRead(GAS_SENSOR);   // 0 - 4095
  Serial.print("Gas Analog Value: ");
  Serial.println(gasValue);

  // Send raw gas value
  firebasePut("gas/value", String(gasValue));

  // Gas status
  String gasStatus;
  if (gasValue < 1000) gasStatus = "SAFE";
  else if (gasValue < 2000) gasStatus = "WARNING";
  else gasStatus = "DANGER";

  Serial.println("Gas Status: " + gasStatus);
  firebasePut("gas/status", "\"" + gasStatus + "\"");  // Note the quotes for string

  // ---------------- DHT11 SENSOR ----------------
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (!isnan(temperature) && !isnan(humidity)) {
    Serial.print("Temperature: "); Serial.println(temperature);
    Serial.print("Humidity: "); Serial.println(humidity);

    firebasePut("temperature", String(temperature));
    firebasePut("humidity", String(humidity));
  } else {
    Serial.println("Failed to read DHT!");
  }

  Serial.println("-----------------------------");
  delay(5000);
}