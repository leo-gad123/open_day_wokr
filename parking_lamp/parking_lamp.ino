#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ================= WIFI =================
const char* WIFI_SSID = "Mango_F315E3";
const char* WIFI_PASSWORD = "5HB84387CR";

// ================= FIREBASE =================
const char* FIREBASE_HOST = "https://home-d9fb3-default-rtdb.firebaseio.com";

// ================= RELAYS =================
#define LAMP_RELAY 23
#define PUMP_RELAY 21

// ================= ULTRASONIC =================
#define TRIG1 5
#define ECHO1 18
#define TRIG2 26
#define ECHO2 27

// ===== Previous States =====
int lastSlot1State = -1;
int lastSlot2State = -1;

String lastLampState = "";
String lastPumpState = "";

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

// ----------------- ULTRASONIC -----------------

long readUltrasonic(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  long distance = duration * 0.034 / 2;

  return distance;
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

// ----------------- SETUP -----------------

void setup() {

  Serial.begin(115200);

  pinMode(LAMP_RELAY, OUTPUT);
  pinMode(PUMP_RELAY, OUTPUT);

  digitalWrite(LAMP_RELAY, LOW);
  digitalWrite(PUMP_RELAY, LOW);

  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);

  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);

  connectWiFi();

  firebasePut("device_status", "\"ONLINE\"");
}

// ----------------- LOOP -----------------

void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  // ================= LAMP =================

  String lampState = firebaseGet("lamp");
  lampState.replace("\"","");
  lampState.trim();

  if (lampState != lastLampState) {

    digitalWrite(LAMP_RELAY, lampState == "ON");

    lastLampState = lampState;

    Serial.println("Lamp -> " + lampState);
  }

  // ================= WATER PUMP =================

  String pumpState = firebaseGet("water_pump");
  pumpState.replace("\"","");
  pumpState.trim();

  if (pumpState != lastPumpState) {

    digitalWrite(PUMP_RELAY, pumpState == "ON");

    lastPumpState = pumpState;

    Serial.println("Pump -> " + pumpState);
  }

  // ================= PARKING SLOT 1 =================

  long distance1 = readUltrasonic(TRIG1, ECHO1);

  int slot1State = (distance1 > 0 && distance1 < 30) ? 1 : 0;

  if (slot1State != lastSlot1State) {

    firebasePut("parking/slot1", String(slot1State));

    lastSlot1State = slot1State;
  }

  // ================= PARKING SLOT 2 =================

  long distance2 = readUltrasonic(TRIG2, ECHO2);

  int slot2State = (distance2 > 0 && distance2 < 20) ? 1 : 0;

  if (slot2State != lastSlot2State) {

    firebasePut("parking/slot2", String(slot2State));

    lastSlot2State = slot2State;
  }

  delay(2000);
}