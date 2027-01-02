#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <math.h>

// -------- Credentials --------
#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define AIO_USERNAME  "ullashg"
#define AIO_KEY       ""

#define MQTT_SERVER   "io.adafruit.com"
#define MQTT_PORT     1883

// -------- Pins --------
#define PIN_SERVO     18
#define PIN_LED       2     // Red alert LED (220 ohm resistor)
#define PIN_BUZZER    27    // Buzzer (passive PWM; swap to digitalWrite if active)
#define OLED_SDA      21
#define OLED_SCL      22

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Servo bedServo;

// -------- Topics (4 feeds) --------
static const char* TOPIC_CMD_ANGLE = AIO_USERNAME "/feeds/bed-angle-cmd";
static const char* TOPIC_COND      = AIO_USERNAME "/feeds/bed-condition";
static const char* TOPIC_ACTUAL    = AIO_USERNAME "/feeds/bed-angle-actual";
static const char* TOPIC_STATUS    = AIO_USERNAME "/feeds/bed-status";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// -------- State --------
float  targetAngle     = 10.0f;
float  actualAngle     = 10.0f;
String conditionState  = "NORMAL";
bool   manualActive    = false;
bool   buzzerAttached  = false;

// Motion & timing limits
const float    MAX_STEP_DEG       = 3.0f;   // Smooth ramp per 250 ms tick
const float    MAX_SINGLE_JUMP    = 45.0f;  // Guard against abrupt manual jumps
const uint32_t MOVE_TICK_MS       = 250;
const uint32_t ALARM_BLINK_MS     = 200;
const uint32_t MQTT_RETRY_MS      = 3000;
const uint32_t MIN_PUB_SPACING_MS = 2500;
const uint32_t HEARTBEAT_MS       = 5000;

// Condition target angles
const float ANGLE_NORMAL      = 10.0f;
const float ANGLE_RESPIRATORY = 45.0f;
const float ANGLE_CRITICAL    = 90.0f;

uint32_t lastMoveMs      = 0;
uint32_t lastPubMs       = 0;
uint32_t lastBlinkMs     = 0;
uint32_t lastMqttRetryMs = 0;
bool     blinkState      = false;
bool     forcePubNext    = true;
float    lastPubAngle    = -999.0f;
String   lastPubStatus   = "";

float clampAngle(float angle) {
  if (angle < 0.0f) return 0.0f;
  if (angle > 90.0f) return 90.0f;
  return angle;
}

void setBuzzer(bool on) {
  if (on) {
    if (!buzzerAttached) {
      ledcAttach(PIN_BUZZER, 2200, 8);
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

void applyConditionTarget() {
  if (conditionState == "CRITICAL") {
    targetAngle = ANGLE_CRITICAL;
  } else if (conditionState == "RESPIRATORY") {
    targetAngle = ANGLE_RESPIRATORY;
  } else {
    targetAngle = ANGLE_NORMAL;
  }
  targetAngle = clampAngle(targetAngle);
}

bool isAlarmActive() {
  return (conditionState == "CRITICAL") || (actualAngle >= 89.5f);
}

const char* computeStatus(bool clampedJump) {
  if (isAlarmActive()) {
    return "EMERGENCY_90";
  }
  if (clampedJump && fabsf(targetAngle - actualAngle) > 2.0f) {
    return "HOLD_SAFE";
  }
  if (fabsf(targetAngle - actualAngle) > 0.5f) {
    return manualActive ? "SMOOTH_MOVE" : "AUTO_ELEVATING";
  }
  return "READY";
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  char buf[32];
  unsigned int n = (length < sizeof(buf) - 1) ? length : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = '\0';

  String t(topic);
  String val(buf);
  val.trim();
  val.toUpperCase();
  Serial.printf("[RX] %s => %s\n", t.c_str(), val.c_str());

  if (t == TOPIC_CMD_ANGLE) {
    targetAngle = clampAngle(val.toFloat());
    manualActive = true;
    // No forcePubNext here to avoid slider burst throttling
  } else if (t == TOPIC_COND) {
    if (val == "NORMAL" || val == "RESPIRATORY" || val == "CRITICAL") {
      conditionState = val;
      manualActive = false;
      applyConditionTarget();
      forcePubNext = true;
    } else {
      Serial.printf("[WARN] Ignored bed-condition value: %s\n", val.c_str());
    }
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.printf("\n[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
}

void ensureMQTT() {
  if (mqttClient.connected()) return;
  uint32_t now = millis();
  if (now - lastMqttRetryMs < MQTT_RETRY_MS) return;
  lastMqttRetryMs = now;

  String cid = "wokwi-bed-" + String(random(0xffff), HEX);
  if (mqttClient.connect(cid.c_str(), AIO_USERNAME, AIO_KEY)) {
    Serial.println("[MQTT] Connected");
    mqttClient.subscribe(TOPIC_CMD_ANGLE);
    mqttClient.subscribe(TOPIC_COND);
    forcePubNext = true;
  } else {
    Serial.printf("[MQTT] rc=%d, retry in 3s\n", mqttClient.state());
  }
}

void drawOled(const char* status) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("BED: %s", status);

  display.setCursor(0, 14);
  display.printf("Cond: %s", conditionState.c_str());

  display.setTextSize(2);
  display.setCursor(0, 28);
  display.printf("%.0f deg", actualAngle);

  display.setTextSize(1);
  display.setCursor(0, 54);
  display.printf("Target: %.0f deg", targetAngle);
  display.display();
}

void publishTelemetry(const char* status, uint32_t now) {
  char buf[16];
  snprintf(buf, sizeof(buf), "%.0f", actualAngle);
  bool okActual = mqttClient.publish(TOPIC_ACTUAL, buf);
  mqttClient.loop();
  bool okStatus = mqttClient.publish(TOPIC_STATUS, status);

  Serial.printf("[TX] cond=%s actual=%s (ok=%d) status=%s (ok=%d)\n",
                conditionState.c_str(), buf, okActual ? 1 : 0,
                status, okStatus ? 1 : 0);

  lastPubAngle = actualAngle;
  lastPubStatus = status;
  lastPubMs = now;
  forcePubNext = false;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  setBuzzer(false);

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[OLED] SSD1306 init failed");
  } else {
    display.clearDisplay();
    display.display();
  }

  bedServo.attach(PIN_SERVO, 500, 2400);
  actualAngle = clampAngle(actualAngle);
  bedServo.write((int)roundf(actualAngle));

  applyConditionTarget();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setKeepAlive(60);
  mqttClient.setSocketTimeout(15);
  mqttClient.setCallback(mqttCallback);
  connectWiFi();
  ensureMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  ensureMQTT();
  mqttClient.loop();

  uint32_t now = millis();

  if (now - lastMoveMs >= MOVE_TICK_MS) {
    lastMoveMs = now;

    bool clampedJump = false;
    float desired = clampAngle(targetAngle);

    if (manualActive && fabsf(desired - actualAngle) > MAX_SINGLE_JUMP) {
      desired = actualAngle + ((desired > actualAngle) ? MAX_SINGLE_JUMP : -MAX_SINGLE_JUMP);
      desired = clampAngle(desired);
      clampedJump = true;
    }

    float diff = desired - actualAngle;
    if (fabsf(diff) <= MAX_STEP_DEG) {
      actualAngle = desired;
    } else {
      actualAngle += (diff > 0.0f) ? MAX_STEP_DEG : -MAX_STEP_DEG;
    }
    actualAngle = clampAngle(actualAngle);

    bedServo.write((int)roundf(actualAngle));

    const char* status = computeStatus(clampedJump);
    drawOled(status);
    Serial.printf("[STATE] cond=%s manual=%d target=%.1f actual=%.1f status=%s\n",
                  conditionState.c_str(), manualActive ? 1 : 0, targetAngle, actualAngle, status);

    bool minSpacingMet = (now - lastPubMs >= MIN_PUB_SPACING_MS);
    bool angleMoved    = (fabsf(actualAngle - lastPubAngle) >= 5.0f);
    bool statusChanged = (lastPubStatus != status);
    bool heartbeatDue  = (now - lastPubMs >= HEARTBEAT_MS);

    if (mqttClient.connected() && minSpacingMet &&
        (forcePubNext || angleMoved || statusChanged || heartbeatDue)) {
      publishTelemetry(status, now);
    }
  }

  if (isAlarmActive()) {
    if (now - lastBlinkMs >= ALARM_BLINK_MS) {
      lastBlinkMs = now;
      blinkState = !blinkState;
      digitalWrite(PIN_LED, blinkState ? HIGH : LOW);
      setBuzzer(blinkState);
    }
  } else {
    digitalWrite(PIN_LED, LOW);
    setBuzzer(false);
    blinkState = false;
  }
}
