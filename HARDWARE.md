# Hardware Design & Wiring Guide

This document details the dual-mode PWM power board designed in **Proteus (ISIS & ARES)**, its bill of materials, mode-selection jumper wiring, and operating precautions.

---

## 1. Schematic & PCB Layout

| Proteus ISIS Schematic | Proteus ARES PCB Layout |
| :---: | :---: |
| ![Proteus ISIS Schematic](images/proteus_schematic.png) | ![Proteus ARES PCB Layout](images/pcb_layout.png) |

Project source file: [`hardware/proteus/NE555_PCB_Final2.pdsprj`](../hardware/proteus/NE555_PCB_Final2.pdsprj)

---

## 2. Circuit Architecture

The board is divided into three functional blocks:

1. **Local PWM Generator (Manual Mode):**
   - Built around an **NE555 (`U1`)** timer configured with a **100 kΩ potentiometer (`RV2`)**, steering diodes **1N4148 (`D2`, `D3`)**, **1 kΩ resistor (`R6`)**, and a **0.1 µF timing capacitor (`C1`)**.
   - Varying `RV2` adjusts the charge/discharge ratio through `D2`/`D3`, changing the duty cycle continuously without requiring Wi-Fi or a microcontroller.

2. **Mode Selector (`JP1`):**
   - A 2-pin selector header (`JP1`) routes either the **NE555 output (pin 3)** or the **ESP32 PWM signal** into the gate driver input (`R3`).

3. **Gate Driver & Power Output Stage:**
   - Input NPN stage: `R3` (1 kΩ) + **2N3904 (`Q1`)**.
   - Level-shifting / driver stage: `R4` (1 kΩ), `R2` (4.7 kΩ), **2N3906 (`Q3`)**, `R1` (1 kΩ), **1N4148 (`D4`)**, **2N3906 (`Q2`)**, and gate resistor `R5` (100 Ω).
   - Power switch: N-channel power MOSFET **`Q5` (`IRF610` in schematic)** with a **1N4007 (`D1`)** flyback diode across the load terminals for inductive loads (such as DC motors).

> **Note:** In the original academic project report, `Q5` was referenced as `IRF910`, while the Proteus schematic specifies `IRF610`. Verify the pinout and voltage/current ratings of your actual MOSFET before soldering.

---

## 3. Bill of Materials (BOM)

| Ref | Component | Value / Part | Qty | Role |
| :--- | :--- | :--- | :---: | :--- |
| `U1` | Timer IC | `NE555` | 1 | Local PWM oscillator |
| `Q1` | NPN Transistor | `2N3904` | 1 | Input buffer / inverter |
| `Q2`, `Q3` | PNP Transistor | `2N3906` | 2 | Gate driver stage |
| `Q5` | N-Channel MOSFET | `IRF610` | 1 | Power load switch |
| `D1` | Rectifier Diode | `1N4007` | 1 | Flyback protection across load |
| `D2`, `D3`, `D4` | Signal Diode | `1N4148` | 3 | PWM steering & gate drive |
| `RV2` | Potentiometer | `100 kΩ` | 1 | Manual duty-cycle control |
| `C1` | Capacitor | `0.1 µF` | 1 | NE555 timing capacitor |
| `R1`, `R3`, `R4`, `R6` | Resistor | `1 kΩ` | 4 | Bias / base / timing |
| `R2` | Resistor | `4.7 kΩ` | 1 | Driver pull-up / divider |
| `R5` | Resistor | `100 Ω` | 1 | MOSFET gate resistor |
| `JP1` | Pin Header / Jumper | 2-pin | 1 | Manual / ESP32 mode selector |

---

## 4. Physical Connectors & Wiring

| Power & Load Connector | Jumper `JP1` Selector |
| :---: | :---: |
| ![Power Connector](images/power_connector.png) | ![Jumper JP1](images/jumper_jp1.png) |

### Manual Mode (Potentiometer Control)
1. Connect a **9 V – 12 V DC** supply to the power connector (**+** red wire, **–** black wire).
2. Connect the DC load (motor, lamp, etc.) to the output terminal block.
3. Place jumper **`JP1`** in the **Manual** position (connecting the NE555 output to the driver stage).
4. Turn `RV2` to vary load power smoothly from 0% to 100%.

### Remote Mode (ESP32 + ThingsBoard)
1. Power the power board with **9 V – 12 V DC** (as above).
2. Power the **ESP32 Dev Module** via USB.
3. Connect **common ground (`GND`)** between the ESP32 and the power board.
4. Connect the **ESP32 PWM signal (`GPIO 4` or `GPIO 18`)** to the **`ESP32` side of `JP1`** (with the manual jumper removed / switched to ESP32 position).

---

## 5. Safety Precautions

- **Double-check DC polarity** (`+` / `–`) before energizing the board.
- **Do not touch exposed traces or heatsinks** while powered.
- **Respect current limits:** keep continuous load current within **~1 A** (or size MOSFET/heatsink accordingly).
- Always keep the **1N4007 flyback diode (`D1`)** installed when driving inductive loads like DC motors.
