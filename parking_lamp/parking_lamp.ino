#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ================= WIFI =================
#define WIFI_SSID "EdNet"
#define WIFI_PASSWORD "Huawei@123"

// ================= FIREBASE =================
const char* FIREBASE_HOST = "https://home-d9fb3-default-rtdb.firebaseio.com";

// ================= PINS =================
#define LAMP_RELAY 27
#define ULTRA_FRONT_TRIG 18
#define ULTRA_FRONT_ECHO 5
#define ULTRA_REAR_TRIG 21
#define ULTRA_REAR_ECHO 19

// ----------------- HELPER FUNCTIONS -----------------
long readUltrasonicDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  long distance = duration * 0.034 / 2;
  if (distance == 0) distance = 300;
  return distance;
}

int getParkingStatus() {
  long frontDist = readUltrasonicDistance(ULTRA_FRONT_TRIG, ULTRA_FRONT_ECHO);
  long rearDist  = readUltrasonicDistance(ULTRA_REAR_TRIG, ULTRA_REAR_ECHO);
  Serial.println(String ("first: ")+frontDist);
  Serial.println(String ("second: ")+rearDist);

  const int threshold = 30;
  bool frontOccupied = frontDist < threshold;
  bool rearOccupied  = rearDist  < threshold;

  // ---- Serial output for debugging ----
  Serial.print("Front Distance: "); Serial.print(frontDist); Serial.print(" cm | ");
  Serial.print("Rear Distance: "); Serial.print(rearDist); Serial.print(" cm | ");
  Serial.print("Front Occupied: "); Serial.print(frontOccupied ? "YES" : "NO"); Serial.print(" | ");
  Serial.print("Rear Occupied: "); Serial.println(rearOccupied ? "YES" : "NO");

  if (frontOccupied && rearOccupied) return 0; // all occupied
  if (frontOccupied || rearOccupied) return 1; // one free
  return 2;                                     // all free
}

int firebasePut(String path, String value) {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String(FIREBASE_HOST) + "/" + path + ".json";

  http.begin(client, url);
  int code = http.PUT(value);

  if (code > 0) {
    Serial.print("✅ PUT "); Serial.print(path); Serial.print(" Code: "); Serial.println(code);
  } else {
    Serial.print("❌ Failed PUT "); Serial.print(path); Serial.print(" Error: ");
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
    Serial.print("✅ GET "); Serial.print(path); Serial.print(" Code: "); Serial.println(code);
  } else {
    Serial.print("❌ Failed GET "); Serial.print(path); Serial.print(" Error: ");
    Serial.println(http.errorToString(code));
  }

  http.end();
  return result;
}

// ----------------- SETUP -----------------
void setup() {
  Serial.begin(115200);
  pinMode(LAMP_RELAY, OUTPUT);
  pinMode(ULTRA_FRONT_TRIG, OUTPUT);
  pinMode(ULTRA_FRONT_ECHO, INPUT);
  pinMode(ULTRA_REAR_TRIG, OUTPUT);
  pinMode(ULTRA_REAR_ECHO, INPUT);

  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\n✅ WiFi Connected");
  Serial.print("IP Address: "); Serial.println(WiFi.localIP());
}

// ----------------- LOOP -----------------
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi disconnected. Reconnecting...");
    WiFi.reconnect();
    delay(5000);
    return;
  }

  // ===== LAMP =====
  String lampState = firebaseGet("lamp");
  lampState.replace("\"", "");
  lampState.trim();
  if (lampState == "ON") {
    digitalWrite(LAMP_RELAY, HIGH);
    Serial.println("💡 Lamp ON");
  } else {
    digitalWrite(LAMP_RELAY, LOW);
    Serial.println("💡 Lamp OFF");
  }

  // ===== PARKING STATUS =====
  int parkingState = getParkingStatus();

  // ---- Serial monitor ----
  Serial.print("🚗 Parking status code sent to Firebase: ");
  Serial.println(parkingState);

  firebasePut("parking", String(parkingState));

  Serial.println("-----------------------------------");
  delay(2000);
}