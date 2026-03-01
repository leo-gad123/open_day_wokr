#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WiFiManager.h>

// ================= FIREBASE =================
const char* FIREBASE_HOST = "https://home-d9fb3-default-rtdb.firebaseio.com";

// ================= PINS =================
#define LAMP_RELAY 27

// ===== Ultrasonic Slot 1 =====
#define TRIG1 5
#define ECHO1 18

// ===== Ultrasonic Slot 2 =====
#define TRIG2 17
#define ECHO2 16

WiFiManager wm;

// ===== Previous States (to avoid unnecessary Firebase updates) =====
int lastSlot1State = -1;
int lastSlot2State = -1;
String lastLampState = "";

// ----------------- FIREBASE FUNCTIONS -----------------

int firebasePut(String path, String value) {
  WiFiClientSecure client;
  client.setInsecure();   // For testing only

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
    Serial.print("GET ");
    Serial.print(path);
    Serial.print(" -> ");
    Serial.println(code);
  } else {
    Serial.print("GET Failed: ");
    Serial.println(http.errorToString(code));
  }

  http.end();
  return result;
}

// ----------------- ULTRASONIC FUNCTION -----------------

long readUltrasonic(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // timeout 30ms
  long distance = duration * 0.034 / 2;

  return distance;
}

// ----------------- WIFI SETUP -----------------

void setupWiFi() {
  Serial.println("Starting WiFiManager...");
  wm.setConfigPortalTimeout(180);

  bool res = wm.autoConnect("SmartHome_AP");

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

  // Lamp
  pinMode(LAMP_RELAY, OUTPUT);
  digitalWrite(LAMP_RELAY, LOW);

  // Ultrasonic pins
  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);

  setupWiFi();

  // Set device online
  firebasePut("device_status", "\"ONLINE\"");
}

// ----------------- LOOP -----------------

void loop() {

  // Reconnect WiFi if lost
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi Lost. Reconnecting...");
    wm.autoConnect("SmartHome_AP");
  }

  // ================= LAMP CONTROL =================
  String lampState = firebaseGet("lamp");
  lampState.replace("\"", "");
  lampState.trim();

  if (lampState != lastLampState) {

    if (lampState == "ON") {
      digitalWrite(LAMP_RELAY, HIGH);
      Serial.println("Lamp ON");
    } else {
      digitalWrite(LAMP_RELAY, LOW);
      Serial.println("Lamp OFF");
    }

    lastLampState = lampState;
  }

  // ================= PARKING SLOT 1 =================
  long distance1 = readUltrasonic(TRIG1, ECHO1);
  Serial.print("Slot1 Distance: ");
  Serial.println(distance1);

  int slot1State = (distance1 > 0 && distance1 < 30) ? 1 : 0;

  if (slot1State != lastSlot1State) {
    firebasePut("parking/slot1", String(slot1State));
    lastSlot1State = slot1State;
    Serial.println("Slot1 Updated");
  }

  // ================= PARKING SLOT 2 =================
  long distance2 = readUltrasonic(TRIG2, ECHO2);
  Serial.print("Slot2 Distance: ");
  Serial.println(distance2);

  int slot2State = (distance2 > 0 && distance2 < 30) ? 1 : 0;

  if (slot2State != lastSlot2State) {
    firebasePut("parking/slot2", String(slot2State));
    lastSlot2State = slot2State;
    Serial.println("Slot2 Updated");
  }

  Serial.println("-----------------------------");
  delay(2000);
}