#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define AIO_USERNAME  "ullashg"
#define AIO_KEY       "YOUR_AIO_KEY"

#define MQTT_SERVER   "io.adafruit.com"
#define MQTT_PORT     1883

#define PIN_LED       2
#define PIN_BUZZER    27
#define OLED_SDA      21
#define OLED_SCL      22

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

static const char* TOPIC_CMD     = AIO_USERNAME "/feeds/dosage-cmd";
static const char* TOPIC_CONFIRM = AIO_USERNAME "/feeds/dosage-confirm";
static const char* TOPIC_ACTUAL  = AIO_USERNAME "/feeds/dosage-actual";
static const char* TOPIC_STATUS  = AIO_USERNAME "/feeds/dosage-status";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

float targetDosage    = 0.0f;
float actualDosage    = 0.0f;
bool  criticalOk      = false;
bool  holdConfirm     = false;
bool  buzzerAttached  = false;

const float MAX_STEP_UP      = 5.0f;
const float MAX_STEP_DOWN    = 15.0f;
const float WARN_THRESHOLD   = 60.0f;
const float CRIT_THRESHOLD   = 80.0f;
const float HIGH_CRIT_THRESH = 85.0f;

uint32_t lastStepMs    = 0;
uint32_t lastPubMs     = 0;
uint32_t lastBlinkMs   = 0;
bool     blinkState    = false;
float    lastPubActual = -999.0f;
String   lastPubStatus = "";

void setBuzzer(bool on) {
  if (on) {
    if (!buzzerAttached) {
      ledcAttach(PIN_BUZZER, 2400, 8);
      buzzerAttached = true;
    }
    ledcWrite(PIN_BUZZER, 128);
  } else {
    if (buzzerAttached) {
      ledcWrite(PIN_BUZZER, 0);
      ledcDetach(PIN_BUZZER);
      buzzerAttached = false;
    }
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  char buf[32];
  unsigned int n = (length < sizeof(buf) - 1) ? length : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = '\0';

  String t(topic);
  String val(buf);
  val.trim();
  Serial.printf("[RX] %s => %s\n", t.c_str(), val.c_str());

  if (t == TOPIC_CMD) {
    float v = val.toFloat();
    if (v < 0.0f) v = 0.0f;
    if (v > 100.0f) v = 100.0f;
    targetDosage = v;
  } else if (t == TOPIC_CONFIRM) {
    criticalOk = (val == "1" || val.equalsIgnoreCase("true") || val.equalsIgnoreCase("on"));
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
  }
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    String cid = "wokwi-dosage-" + String(random(0xffff), HEX);
    if (mqttClient.connect(cid.c_str(), AIO_USERNAME, AIO_KEY)) {
      mqttClient.subscribe(TOPIC_CMD);
      mqttClient.subscribe(TOPIC_CONFIRM);
    } else {
      delay(2000);
    }
  }
}

const char* computeStatus(float dose, bool holding) {
  if (holding) return "HOLD_CONFIRM";
  if (dose > HIGH_CRIT_THRESH) return "HIGHLY_CRITICAL";
  if (dose > CRIT_THRESHOLD) return "CRITICAL";
  if (dose >= WARN_THRESHOLD) return "WARNING";
  return "NORMAL";
}

void drawOled(const char* status) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("INFUSION: %s", status);

  display.setCursor(0, 18);
  display.printf("Target: %.1f mg/hr", targetDosage);

  display.setTextSize(2);
  display.setCursor(0, 32);
  display.printf("%.1f", actualDosage);
  display.setTextSize(1);
  display.print(" mg/hr");

  display.setCursor(0, 54);
  display.printf("CRIT>80  CONF:%s", criticalOk ? "YES" : "NO");
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  setBuzzer(false);

  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  connectWiFi();
  connectMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqttClient.connected()) connectMQTT();
  mqttClient.loop();

  uint32_t now = millis();

  if (now - lastStepMs >= 2000) {
    lastStepMs = now;

    float effectiveTarget = targetDosage;
    holdConfirm = false;

    if (targetDosage > CRIT_THRESHOLD && !criticalOk) {
      effectiveTarget = CRIT_THRESHOLD;
      holdConfirm = true;
    }

    float diff = effectiveTarget - actualDosage;
    if (diff > MAX_STEP_UP) actualDosage += MAX_STEP_UP;
    else if (diff < -MAX_STEP_DOWN) actualDosage -= MAX_STEP_DOWN;
    else actualDosage = effectiveTarget;

    const char* status = computeStatus(actualDosage, holdConfirm);
    drawOled(status);
    Serial.printf("[STATE] target=%.1f actual=%.1f conf=%d status=%s\n",
                  targetDosage, actualDosage, criticalOk ? 1 : 0, status);

    bool changed = (fabsf(actualDosage - lastPubActual) >= 1.0f) || (lastPubStatus != status);
    if (changed || (now - lastPubMs >= 20000)) {
      char buf[16];
      snprintf(buf, sizeof(buf), "%.1f", actualDosage);
      mqttClient.publish(TOPIC_ACTUAL, buf);
      mqttClient.loop();
      mqttClient.publish(TOPIC_STATUS, status);

      lastPubActual = actualDosage;
      lastPubStatus = status;
      lastPubMs = now;
    }
  }

  if (actualDosage > HIGH_CRIT_THRESH) {
    if (now - lastBlinkMs >= 150) {
      lastBlinkMs = now;
      blinkState = !blinkState;
      digitalWrite(PIN_LED, blinkState ? HIGH : LOW);
      setBuzzer(blinkState);
    }
  } else if (actualDosage > CRIT_THRESHOLD) {
    setBuzzer(false);
    if (now - lastBlinkMs >= 600) {
      lastBlinkMs = now;
      blinkState = !blinkState;
      digitalWrite(PIN_LED, blinkState ? HIGH : LOW);
    }
  } else {
    digitalWrite(PIN_LED, LOW);
    setBuzzer(false);
    blinkState = false;
  }
}
