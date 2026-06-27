#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <time.h>

// ================= WiFi =================
// const char* WIFI_SSID = "mona";
// const char* WIFI_PASSWORD = "123456789mona";
const char* WIFI_SSID = "WE";
const char* WIFI_PASSWORD = "062004mo.me.com";

// ================= Firebase =================
#define API_KEY "YOUR_API_KEY"
#define DATABASE_URL "https://smartcity-iot-7ae29-default-rtdb.firebaseio.com/"
#define USER_EMAIL "smartcity@gmail.com"
#define USER_PASSWORD "YOUR_PASSWORD"

FirebaseData fbData;
FirebaseConfig config;
FirebaseAuth auth;

// ================= Pins =================
#define MQ2 A0
#define LED D1
#define BUZZER D4
#define TRIG D7
#define ECHO D6

int threshold = 500;

// Ultrasonic calibration
float distanceEmpty = 19.346;
float distanceFull  = 2.0;

// ================= Time =================
String getTimestamp() {
  time_t now = time(nullptr);
  struct tm* t = localtime(&now);

  char buf[40];
  sprintf(buf,"%04d-%02d-%02d %02d:%02d:%02d",
          t->tm_year + 1900,
          t->tm_mon + 1,
          t->tm_mday,
          t->tm_hour,
          t->tm_min,
          t->tm_sec);
  return String(buf);
}

// ================= Setup =================
void setup() {
  Serial.begin(115200);

  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  configTime(3 * 3600, 0, "pool.ntp.org");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

// ================= 🔥 GAS =================
void readGas() {

  int gas = analogRead(MQ2);
  bool alert = gas > threshold;

  digitalWrite(BUZZER, alert);
  digitalWrite(LED, alert);

  Firebase.setInt(fbData, "/fire_emergency/sensor_mq2/value", gas);
  Firebase.setString(fbData, "/fire_emergency/sensor_mq2/status", alert ? "Danger" : "Normal");

  if(alert){
    Firebase.setString(fbData, "/fire_emergency/sensor_mq2/last_triggered", getTimestamp());
  }
}

// ================= 🗑️ BIN =================
void readBin() {

  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH);
  if(duration == 0) return;

  float distance = duration * 0.034 / 2;

  float fill = ((distanceEmpty - distance) / (distanceEmpty - distanceFull)) * 100;

  if(fill < 0) fill = 0;
  if(fill > 100) fill = 100;

  String status;
  if(fill < 33) status = "Empty";
  else if(fill < 66) status = "Medium";
  else status = "Full";

  Firebase.setFloat(fbData, "/smart_bins/bin1/distance_cm", distance);
  Firebase.setFloat(fbData, "/smart_bins/bin1/fill_level", fill);
  Firebase.setString(fbData, "/smart_bins/bin1/status", status);
  Firebase.setString(fbData, "/smart_bins/bin1/last_update", getTimestamp());
}

// ================= Loop =================
void loop() {

  readGas();   // 🔥
  readBin();   // 🗑️

  delay(1000);
}