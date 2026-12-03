# ThingsBoard Cloud & Firmware Setup

This guide explains how to configure the ESP32 firmware and connect it to **ThingsBoard Cloud** for remote PWM control, real-time monitoring, and CSV/Excel telemetry export.

---

## 1. Firmware Configuration

### Prerequisites
- **Arduino IDE** (with **ESP32** board support — **ESP32 Arduino Core 3.x** required for `ledcAttachChannel`)
- Board selection: **`ESP32 Dev Module`**
- Libraries (install via Arduino Library Manager):
  - `PubSubClient`
  - `ArduinoJson`

### Setup Steps
1. Open [`firmware/esp32_pwm_controller/esp32_pwm_controller.ino`](../firmware/esp32_pwm_controller/esp32_pwm_controller.ino) in Arduino IDE.
2. Copy [`config.example.h`](../firmware/esp32_pwm_controller/config.example.h) to `config.h` in the same folder:
   ```cpp
   constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
   constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

   constexpr char TB_SERVER[] = "mqtt.eu.thingsboard.cloud";
   constexpr int  TB_PORT     = 8883;
   constexpr char TB_TOKEN[]  = "YOUR_THINGSBOARD_DEVICE_TOKEN";
   ```
   > `config.h` is listed in `.gitignore` so your credentials are never committed.
3. Select your COM port and upload to the ESP32 (`115200` baud for Serial Monitor).

---

## 2. MQTT & RPC Protocol

The firmware communicates with ThingsBoard Cloud over **MQTTS (port 8883)**:

| Channel | Topic | Payload / Methods |
| :--- | :--- | :--- |
| **Telemetry** (every `3 s` + on change) | `v1/devices/me/telemetry` | `pwm_value`, `pwm_state`, `pwm_duty`, `pwm_pending`, `sw_enabled` |
| **Shared Attributes** | `v1/devices/me/attributes` | `widgetsLocked` (`true` when master switch is OFF) |
| **RPC Requests** | `v1/devices/me/rpc/request/+` | `setValue` (`bool`), `setPending` (`0..100`), `applyPwm` |
| **RPC Responses** | `v1/devices/me/rpc/response/<id>` | `status`, `pwm_value`, `pwm_pending`, `enabled` |

### Staged-Apply Safety Workflow
To prevent accidental power spikes while dragging a slider:
1. **`setValue` (`true`/`false`)** enables or disables the system. Turning it **OFF** immediately resets `pwm_value` and `pwm_pending` to `0` and sets `widgetsLocked: true`.
2. **`setPending` (`0–100`)** stages a target percentage without changing the physical output yet.
3. **`applyPwm`** commits the staged value to `GPIO 4` and `GPIO 18` (`5 kHz`, `8-bit` resolution) and publishes updated telemetry.

---

## 3. ThingsBoard Dashboard Widgets

Using the ThingsBoard web interface or **ThingsBoard Cloud** mobile app (Europe region: `mqtt.eu.thingsboard.cloud`):

| Dashboard Tile | Target Value Slider | Stepper Control |
| :---: | :---: | :---: |
| ![Dashboard Home](images/dashboard_home.png) | ![PWM Slider](images/dashboard_slider.png) | ![PWM Stepper](images/dashboard_stepper.png) |

| Apply Button | Live Gauge | Telemetry History & Export |
| :---: | :---: | :---: |
| ![Apply Value](images/dashboard_apply.png) | ![Live Gauge](images/dashboard_gauge.png) | ![PWM History](images/dashboard_history.png) |

### Operating Sequence
1. Open **ESP32 Dashboard**.
2. Toggle **System Activation** to **ON** (unlocks the slider/stepper/apply controls).
3. Choose the desired duty cycle (`0–100%`) using the slider or stepper.
4. Press **Apply Value** to transmit `applyPwm` to the ESP32.
5. Use the export icon on the **State PWM History** chart to download historical duty-cycle data for analysis.
