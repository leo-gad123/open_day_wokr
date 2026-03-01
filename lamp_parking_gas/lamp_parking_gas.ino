#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "DHT.h"

// ================= WIFI =================
#define WIFI_SSID "EdNet"
#define WIFI_PASSWORD "Huawei@123"

// ================= FIREBASE =================
#define API_KEY "AIzaSyAueb8nNqYmHy2yU-z6MKNBhg1SvMKI00A"
#define DATABASE_URL "https://home-d9fb3-default-rtdb.firebaseio.com/"

// ================= PINS =================
#define LAMP_RELAY 5
#define GAS_SENSOR 4
#define DHTPIN 15
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {

  Serial.begin(115200);

  pinMode(LAMP_RELAY, OUTPUT);
  pinMode(GAS_SENSOR, INPUT);

  dht.begin();

  // ===== WiFi =====
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }

  Serial.println("\nConnected to WiFi!");

  // ===== Firebase Config =====
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase connected!");
}

void loop() {

  // ================= READ LAMP =================
  if (Firebase.RTDB.getString(&fbdo, "/lamp")) {

    String lampState = fbdo.stringData();
    Serial.println("Lamp state: " + lampState);

    if (lampState == "ON") {
      digitalWrite(LAMP_RELAY, HIGH);
    } else {
      digitalWrite(LAMP_RELAY, LOW);
    }

  } else {
    Serial.println("Lamp Read Error: " + fbdo.errorReason());
  }

  // ================= GAS SENSOR =================
  String gasState = digitalRead(GAS_SENSOR) ? "YES" : "NO";

  if (Firebase.RTDB.setString(&fbdo, "/gas", gasState)) {
    Serial.println("Gas sent: " + gasState);
  } else {
    Serial.println("Gas Error: " + fbdo.errorReason());
  }

  // ================= DHT SENSOR =================
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (!isnan(temperature) && !isnan(humidity)) {

    if (Firebase.RTDB.setFloat(&fbdo, "/temperature", temperature)) {
      Serial.print("🌡 Temperature: ");
      Serial.println(temperature);
    }

    if (Firebase.RTDB.setFloat(&fbdo, "/humidity", humidity)) {
      Serial.print("💧 Humidity: ");
      Serial.println(humidity);
    }

  } else {
    Serial.println("Failed to read DHT!");
  }

  delay(5000);
}