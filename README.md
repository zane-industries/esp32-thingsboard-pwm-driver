# Dual-Mode PWM Load Controller with Worldwide Access (NE555 + ESP32 + ThingsBoard)

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Platform: ESP32](https://img.shields.io/badge/MCU-ESP32-green.svg)](firmware/esp32_pwm_controller/esp32_pwm_controller.ino)
[![Cloud: ThingsBoard](https://img.shields.io/badge/IoT-ThingsBoard%20Cloud-teal.svg)](docs/THINGSBOARD_SETUP.md)
[![CAD: Proteus](https://img.shields.io/badge/EDA-Proteus%20ISIS%20%26%20ARES-orange.svg)](hardware/proteus/NE555_PCB_Final2.pdsprj)

A custom-designed **dual-mode PWM power controller** capable of driving DC loads (motors, lamps, resistive loads) either **locally** via an analog **NE555 + potentiometer** circuit or **remotely** via an **ESP32** connected to **ThingsBoard Cloud** over MQTT/TLS. The hardware combines a NE555 oscillator, a mode-selection header, a BJT gate driver, and a power MOSFET stage to deliver a complete, low-cost PWM control platform.

---

## System Architecture

```mermaid
flowchart LR
    subgraph Local["Manual Mode (Offline)"]
        POT["100 kΩ Potentiometer (RV2)"] --> NE555["NE555 PWM Oscillator"]
    end

    subgraph Remote["Remote IoT Mode (Global)"]
        APP["ThingsBoard Web / Mobile App"] -->|MQTTS :8883| ESP["ESP32 Dev Module (GPIO4 / GPIO18)"]
    end

    NE555 --> JP1{"Mode Selector (JP1)"}
    ESP --> JP1
    JP1 --> DRV["BJT Gate Driver (2N3904 + 2N3906)"]
    DRV --> FET["Power MOSFET Stage + 1N4007 Flyback"]
    FET --> LOAD["DC Load (Motor / Lamp, 9–12 V)"]
```

---

## Key Features

- **Dual Control Modes:** Switch cleanly via header `JP1` between **Manual (NE555 + 100 kΩ potentiometer)** and **Remote (ESP32 Wi-Fi)**.
- **Safe Staged Remote Control:** ThingsBoard dashboard requires **System Activation** to be ON, lets you stage a target duty cycle (`0–100%`), and commits it only when **Apply Value** is pressed.
- **Real-Time Telemetry & History:** Publishes live duty cycle, switch state, and historical charts to ThingsBoard Cloud every `3 s` (with data export support).
- **Complete Hardware Pipeline:** Designed and simulated in **Proteus ISIS**, routed in **Proteus ARES**, fabricated on a custom PCB, and validated on hardware.

---

## Hardware & Prototype Gallery

| Proteus Schematic (ISIS) | Custom PCB Layout (ARES) | Assembled PCB Result |
| :---: | :---: | :---: |
| <img src="docs/images/proteus_schematic.png" width="300" alt="Proteus Schematic"> | <img src="docs/images/pcb_layout.png" width="300" alt="PCB Layout"> | <img src="docs/pcb_result.jpg" width="300" alt="Assembled PCB Result"> |

*The final assembled custom PCB with the ESP32 and connected hardware.*

### Earlier Hardware Prototype

<img src="docs/images/hardware_prototype.png" width="400" alt="Earlier Hardware Prototype">

*Earlier hardware prototype, shown separately from the final assembled PCB.*

---

## Repository Structure

```text
.
├── docs/
│   ├── images/                  # Schematic, PCB, hardware, and dashboard screenshots
│   ├── pcb_result.jpg           # Final assembled PCB photo
│   ├── HARDWARE.md              # Circuit breakdown, BOM, wiring, and safety notes
│   └── THINGSBOARD_SETUP.md     # Firmware setup, MQTT/RPC API, and dashboard guide
├── firmware/
│   └── esp32_pwm_controller/
│       ├── esp32_pwm_controller.ino   # ESP32 Arduino sketch (Core 3.x LEDC + MQTTS)
│       └── config.example.h           # Wi-Fi & ThingsBoard credentials template
├── hardware/
│   └── proteus/
│       └── NE555_PCB_Final2.pdsprj    # Proteus ISIS schematic & ARES PCB project
├── .gitignore
├── LICENSE
└── README.md
```

---

## Step-by-Step Guide

### Step 1 — Hardware Wiring & Mode Selection
1. **Connect the DC power supply (`9 V – 12 V`):** Wire `+` (red) and `–` (black) to the board's power terminal block.
2. **Connect the DC load:** Wire your DC motor, lamp, or resistive load (up to ~`1 A` continuous) to the output terminal block.
3. **Choose the control mode via jumper `JP1`:**
   - **Manual Mode (Local):** Place jumper `JP1` on the **Manual** pins so the `NE555` drives the MOSFET stage directly.
   - **Remote Mode (ESP32):** Move `JP1` to the **ESP32** pins, connect common **`GND`** between the ESP32 and the power board, and connect **`GPIO 4`** (or **`GPIO 18`**) to the `ESP32` signal pin of `JP1`.

> For the full schematic breakdown, Bill of Materials (BOM), and safety checklist, see [Hardware Design & Wiring Guide](docs/HARDWARE.md).

### Step 2 — Configure & Flash the ESP32 Firmware
1. **Install Arduino IDE & ESP32 board package:** In Arduino IDE Boards Manager, install **`esp32`** (**Core 3.x** required for `ledcAttachChannel`).
2. **Install required libraries:** From Library Manager, install **`PubSubClient`** and **`ArduinoJson`**.
3. **Create your local config file:** Copy [`firmware/esp32_pwm_controller/config.example.h`](firmware/esp32_pwm_controller/config.example.h) to `config.h` in the same folder and enter your 2.4 GHz Wi-Fi credentials and ThingsBoard token:

   ```cpp
   constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
   constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

   constexpr char TB_SERVER[] = "mqtt.eu.thingsboard.cloud";
   constexpr int  TB_PORT     = 8883;
   constexpr char TB_TOKEN[]  = "YOUR_THINGSBOARD_DEVICE_TOKEN";
   ```

   *(Note: `config.h` is ignored by `.gitignore` so your secrets stay local.)*
4. **Upload the sketch:** Open [`esp32_pwm_controller.ino`](firmware/esp32_pwm_controller/esp32_pwm_controller.ino), select **`ESP32 Dev Module`** and your COM port, then click **Upload**.
5. **Verify connection:** Open the **Serial Monitor** at `115200` baud and confirm both `[WiFi] Connected` and `[TB] Connecting...Connected!` appear.

### Step 3 — Set Up ThingsBoard Cloud & Dashboard
1. **Create a device:** Sign in to [ThingsBoard Cloud](https://thingsboard.cloud/) (Europe region if using `mqtt.eu.thingsboard.cloud`), create a new Device, and copy its **Access Token** into `TB_TOKEN`.
2. **Build or open the dashboard** (web or ThingsBoard Cloud mobile app) with widgets mapped to these RPC methods & telemetry keys:
   - **Power Switch (`System Activation`):** RPC `setValue` (`true` / `false`)
   - **Duty-Cycle Slider / Stepper (`0–100%`):** RPC `setPending` (`int`)
   - **Apply Button (`Apply Value`):** RPC `applyPwm`
   - **Gauge & Time-Series Chart:** Telemetry keys `pwm_value`, `pwm_state`, `pwm_duty`, `sw_enabled` (locked via shared attribute `widgetsLocked`)

> See [ThingsBoard Cloud & Firmware Setup](docs/THINGSBOARD_SETUP.md) for the full MQTT/RPC protocol table and dashboard widget screenshots.

### Step 4 — Operate the Controller
- **In Manual Mode (`JP1` = Manual):** Power on the `9–12 V` supply and turn potentiometer `RV2` to vary load speed/brightness smoothly from `0%` to `100%`. Return `RV2` to zero or cut power before maintenance.
- **In Remote Mode (`JP1` = ESP32):**
  1. Power the `9–12 V` board and plug the ESP32 into USB power.
  2. Open **ESP32 Dashboard** in ThingsBoard and toggle **System Activation** to **ON**.
  3. Set your target percentage (`0–100%`) using the slider or stepper.
  4. Press **Apply Value** — the ESP32 immediately updates the PWM duty cycle and logs live telemetry.
  5. *(Optional)* Export historical `State PWM History` data as CSV/Excel from the chart widget.

---

## Troubleshooting

| Symptom | Likely Cause & Fix |
| :--- | :--- |
| Load does not run in Manual mode | Verify `9–12 V` DC supply polarity, `JP1` in Manual position, and potentiometer `RV2`. |
| ESP32 fails to connect to Wi-Fi | Confirm 2.4 GHz SSID/password in `config.h` and press Reset (`EN`). |
| Dashboard shows *Request timeout* | Check ESP32 USB power, Wi-Fi status in Serial Monitor, and `TB_TOKEN`. |
| Slider / Apply button locked | Toggle **System Activation** to **ON** (`widgetsLocked` unlocks when enabled). |
| Load ignores remote commands | Verify `JP1` is connected to the ESP32 signal + common `GND`, and press **Apply Value**. |

---

## License

This project is licensed under the [MIT License](LICENSE).
