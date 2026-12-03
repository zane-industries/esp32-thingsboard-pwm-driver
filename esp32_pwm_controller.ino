#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Copy config.example.h to config.h and fill in your credentials.
// config.h is git-ignored so secrets are never committed.
#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ===================================================
//  PWM CONFIGURATION (ESP32 Arduino Core 3.x LEDC)
// ===================================================
constexpr int PWM_PIN_1      = 4;
constexpr int PWM_PIN_2      = 18;
constexpr int PWM_FREQUENCY  = 5000;
constexpr int PWM_RESOLUTION = 8;
constexpr int PWM_CHANNEL_1  = 0;
constexpr int PWM_CHANNEL_2  = 1;

constexpr unsigned long TELEMETRY_INTERVAL_MS = 3000;

// ===================================================
//  MQTT TOPICS
// ===================================================
constexpr char TELEMETRY_TOPIC[]  = "v1/devices/me/telemetry";
constexpr char ATTRIBUTES_TOPIC[] = "v1/devices/me/attributes";
constexpr char RPC_TOPIC[]        = "v1/devices/me/rpc/request/+";
constexpr char RPC_RESPONSE[]     = "v1/devices/me/rpc/response/";

// ===================================================
//  STATE VARIABLES
// ===================================================
bool pwmEnabled   = false;
int  pwmPercent   = 0;
int  pwmPending   = 0;
int  pwmDutyCycle = 0;

WiFiClientSecure espClient;
PubSubClient     client(espClient);

// ===================================================
//  PWM APPLY
// ===================================================
void applyPWM() {
  pwmDutyCycle = pwmEnabled ? map(pwmPercent, 0, 100, 0, 255) : 0;
  ledcWrite(PWM_PIN_1, pwmDutyCycle);
  ledcWrite(PWM_PIN_2, pwmDutyCycle);
  Serial.printf("[PWM] Switch: %s | Applied: %d%% | Duty: %d/255\n",
                pwmEnabled ? "ON" : "OFF", pwmPercent, pwmDutyCycle);
}

// ===================================================
//  SEND TELEMETRY
// ===================================================
void sendTelemetry() {
  StaticJsonDocument<192> doc;

  // When switch is OFF, force 0 on gauge and chart
  doc["pwm_value"]   = pwmEnabled ? pwmPercent : 0;
  doc["pwm_state"]   = pwmEnabled ? 1 : 0;
  doc["pwm_duty"]    = pwmEnabled ? pwmDutyCycle : 0;
  doc["pwm_pending"] = pwmEnabled ? pwmPending : 0;
  doc["sw_enabled"]  = pwmEnabled;

  char payload[192];
  serializeJson(doc, payload);
  client.publish(TELEMETRY_TOPIC, payload);
  Serial.printf("[TB] Telemetry: %s\n", payload);
}

// ===================================================
//  SEND SHARED ATTRIBUTES
//  Used to lock/unlock dashboard widgets when OFF
// ===================================================
void sendAttributes() {
  StaticJsonDocument<64> doc;
  doc["widgetsLocked"] = !pwmEnabled;

  char payload[64];
  serializeJson(doc, payload);
  client.publish(ATTRIBUTES_TOPIC, payload);
  Serial.printf("[TB] Attributes: widgetsLocked=%s\n",
                !pwmEnabled ? "true" : "false");
}

// ===================================================
//  SEND RPC RESPONSE
// ===================================================
void sendRpcResponse(const String& requestId, bool success) {
  StaticJsonDocument<128> response;
  response["status"]      = success ? "ok" : "error";
  response["pwm_value"]   = pwmEnabled ? pwmPercent : 0;
  response["pwm_pending"] = pwmEnabled ? pwmPending : 0;
  response["enabled"]     = pwmEnabled;

  char buf[128];
  serializeJson(response, buf);
  client.publish((String(RPC_RESPONSE) + requestId).c_str(), buf);
}

// ===================================================
//  RPC CALLBACK
// ===================================================
void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  message.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    message += static_cast<char>(payload[i]);
  }

  String topicStr  = String(topic);
  String requestId = topicStr.substring(topicStr.lastIndexOf('/') + 1);

  Serial.printf("[RPC] ID:%s | %s\n", requestId.c_str(), message.c_str());

  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, message)) {
    Serial.println("[RPC] JSON parse error");
    return;
  }

  String method = doc["method"].as<String>();

  // Master ON/OFF switch
  if (method == "setValue") {
    pwmEnabled = doc["params"].as<bool>();

    if (!pwmEnabled) {
      pwmPercent = 0;
      pwmPending = 0;
    }

    applyPWM();
    sendTelemetry();
    sendAttributes();
    sendRpcResponse(requestId, true);
    Serial.printf("[RPC] Switch -> %s\n", pwmEnabled ? "ON" : "OFF");
  }
  // Stage target duty cycle (ignored when switch is OFF)
  else if (method == "setPending") {
    if (!pwmEnabled) {
      Serial.println("[RPC] Stepper ignored - switch is OFF");
      sendRpcResponse(requestId, false);
      return;
    }
    int value = doc["params"].as<int>();
    if (value >= 0 && value <= 100) {
      pwmPending = value;
      sendRpcResponse(requestId, true);
      Serial.printf("[RPC] Staged -> %d%%\n", pwmPending);
    } else {
      sendRpcResponse(requestId, false);
    }
  }
  // Apply staged duty cycle (ignored when switch is OFF)
  else if (method == "applyPwm") {
    if (!pwmEnabled) {
      Serial.println("[RPC] Apply ignored - switch is OFF");
      sendRpcResponse(requestId, false);
      return;
    }
    pwmPercent = pwmPending;
    applyPWM();
    sendTelemetry();
    sendRpcResponse(requestId, true);
    Serial.printf("[RPC] Applied -> %d%%\n", pwmPercent);
  }
}

// ===================================================
//  WIFI
// ===================================================
void connectWiFi() {
  Serial.print("[WiFi] Connecting");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\n[WiFi] Connected -> %s\n",
                WiFi.localIP().toString().c_str());
}

// ===================================================
//  THINGSBOARD
// ===================================================
void connectThingsBoard() {
  while (!client.connected()) {
    Serial.print("[TB] Connecting...");
    String clientId = "ESP32_" + String(static_cast<uint32_t>(ESP.getEfuseMac()), HEX);
    if (client.connect(clientId.c_str(), TB_TOKEN, NULL)) {
      Serial.println("Connected!");
      client.subscribe(RPC_TOPIC);
      sendTelemetry();
      sendAttributes();
    } else {
      Serial.printf("Failed. State: %d - Retry in 5s\n", client.state());
      delay(5000);
    }
  }
}

// ===================================================
//  SETUP
// ===================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n[SYS] ESP32 PWM Controller starting...");

  ledcAttachChannel(PWM_PIN_1, PWM_FREQUENCY, PWM_RESOLUTION, PWM_CHANNEL_1);
  ledcAttachChannel(PWM_PIN_2, PWM_FREQUENCY, PWM_RESOLUTION, PWM_CHANNEL_2);
  applyPWM();

  connectWiFi();
  // Note: For production deployments, configure a root CA cert instead of setInsecure().
  espClient.setInsecure();
  client.setBufferSize(512);
  client.setServer(TB_SERVER, TB_PORT);
  client.setCallback(callback);
}

// ===================================================
//  LOOP
// ===================================================
void loop() {
  if (!client.connected()) {
    connectThingsBoard();
  }
  client.loop();

  static unsigned long lastSend = 0;
  if (millis() - lastSend > TELEMETRY_INTERVAL_MS) {
    sendTelemetry();
    lastSend = millis();
  }
}
