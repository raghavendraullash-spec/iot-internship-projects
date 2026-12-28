#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <math.h>

#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define AIO_USERNAME  "ullashg"
#define AIO_KEY       "YOUR_AIO_KEY"

#define MQTT_SERVER   "io.adafruit.com"
#define MQTT_PORT     1883

#define DHT_PIN       4
#define DHT_TYPE      DHT22
#define PIN_HR        34
#define PIN_SPO2      35
#define PIN_BODY_TEMP 32
#define PIN_O2        33
#define PIN_AQI       39
#define PIN_LED       2
#define PIN_BUZZER    27

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

void setBuzzerAlert(bool active) {
  if (active) {
    ledcAttach(PIN_BUZZER, 2000, 8);
    ledcWrite(PIN_BUZZER, 128);
  } else {
    ledcWrite(PIN_BUZZER, 0);
    ledcDetach(PIN_BUZZER);
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.printf("\n[WiFi] Connected: %s\n", WiFi.localIP().toString().c_str());
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "wokwi-dual-" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str(), AIO_USERNAME, AIO_KEY)) {
      Serial.println("[MQTT] Connected to io.adafruit.com");
    } else {
      Serial.printf("[MQTT] Failed, rc=%d. Retrying in 3s...\n", mqttClient.state());
      delay(3000);
    }
  }
}

void publishFeed(const char* feedKey, const char* payload) {
  String topic = String(AIO_USERNAME) + "/feeds/" + feedKey;
  bool ok = mqttClient.publish(topic.c_str(), payload);
  Serial.printf("[%s] %s => %s\n", ok ? "PUB" : "ERR", topic.c_str(), payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  setBuzzerAlert(false);

  dht.begin();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  connectWiFi();
  connectMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqttClient.connected()) connectMQTT();
  mqttClient.loop();

  float hr       = 40.0f + (analogRead(PIN_HR)        / 4095.0f) * 120.0f; // 40 - 160 bpm
  float spo2     = 80.0f + (analogRead(PIN_SPO2)      / 4095.0f) * 20.0f;  // 80 - 100 %
  float bodyTemp = 35.0f + (analogRead(PIN_BODY_TEMP) / 4095.0f) * 5.0f;   // 35 - 40 C
  float o2       = 16.0f + (analogRead(PIN_O2)        / 4095.0f) * 7.5f;   // 16 - 23.5 %
  float aqi      = (analogRead(PIN_AQI)              / 4095.0f) * 300.0f;  // 0 - 300 AQI

  float t = dht.readTemperature();
  float roomTemp = isnan(t) ? 24.0f : t;

  int medAlert = (hr < 50.0f || hr > 120.0f ||
                  spo2 < 92.0f ||
                  bodyTemp < 36.0f || bodyTemp > 38.0f) ? 1 : 0;

  int facAlert = (roomTemp < 18.0f || roomTemp > 30.0f ||
                  o2 < 19.5f ||
                  aqi > 150.0f) ? 1 : 0;

  bool anyAlert = (medAlert == 1 || facAlert == 1);
  digitalWrite(PIN_LED, anyAlert ? HIGH : LOW);
  setBuzzerAlert(anyAlert);

  char hrBuf[16], spo2Buf[16], tempBuf[16], medAlertBuf[8];
  char roomBuf[16], o2Buf[16], aqiBuf[16], facAlertBuf[8];

  snprintf(hrBuf, sizeof(hrBuf), "%.1f", hr);
  snprintf(spo2Buf, sizeof(spo2Buf), "%.1f", spo2);
  snprintf(tempBuf, sizeof(tempBuf), "%.1f", bodyTemp);
  snprintf(medAlertBuf, sizeof(medAlertBuf), "%d", medAlert);
  snprintf(roomBuf, sizeof(roomBuf), "%.1f", roomTemp);
  snprintf(o2Buf, sizeof(o2Buf), "%.1f", o2);
  snprintf(aqiBuf, sizeof(aqiBuf), "%.0f", aqi);
  snprintf(facAlertBuf, sizeof(facAlertBuf), "%d", facAlert);

  publishFeed("med-hr", hrBuf);       delay(800);
  publishFeed("med-spo2", spo2Buf);   delay(800);
  publishFeed("med-temp", tempBuf);   delay(800);
  publishFeed("med-alert", medAlertBuf); delay(800);
  publishFeed("fac-temp", roomBuf);   delay(800);
  publishFeed("fac-o2", o2Buf);       delay(800);
  publishFeed("fac-aqi", aqiBuf);     delay(800);
  publishFeed("fac-alert", facAlertBuf);

  delay(13600); // ~20s total per cycle
}
