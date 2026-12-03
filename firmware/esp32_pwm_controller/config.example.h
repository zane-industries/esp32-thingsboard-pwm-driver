#pragma once

// WiFi credentials (2.4 GHz network required by ESP32)
constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// ThingsBoard Cloud MQTT configuration (TLS over port 8883)
constexpr char TB_SERVER[] = "mqtt.eu.thingsboard.cloud";
constexpr int  TB_PORT     = 8883;
constexpr char TB_TOKEN[]  = "YOUR_THINGSBOARD_DEVICE_TOKEN";
