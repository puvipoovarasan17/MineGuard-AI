# 🛡️ MineGuard AI
### AI-Assisted Underground Mine Safety, Multi-Gas Monitoring & Rescue Rover System

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Domain](https://img.shields.io/badge/Domain-Underground%20Mining%20%7C%20IoT%20%7C%20Robotics-orange.svg)]()
[![Hardware](https://img.shields.io/badge/Hardware-ESP32%20%7C%20SX1278%20LoRa%20%7C%20BME280-green.svg)]()
[![AI/ML](https://img.shields.io/badge/AI-Multi--Sensor%20Risk%20Classifier-brightgreen.svg)]()

> **⚠️ Engineering & Academic Disclaimer:**  
> **MineGuard AI is an independent academic research and proof-of-concept prototype.** It is designed for laboratory simulation and student engineering demonstrations. It is **NOT** an intrinsically safe (IS) certified product, nor is it rated by MSHA/ATEX/IECEx for explosive coal mine atmospheres.

---

## 📌 1. Problem Statement & Motivation
Underground mining environments expose personnel to hazardous atmospheric risks including **Methane ($CH_4$) gas accumulation, toxic Carbon Monoxide ($CO$), fire ignition, and tunnel cave-ins**. Post-disaster reconnaissance frequently endangers rescue teams due to unverified tunnel conditions.

**MineGuard AI** bridges this gap by deploying a mesh of **Fixed Monitoring Nodes** along tunnel sections and an autonomous **Rescue Exploration Rover** communicating over subterranean **LoRa RF links** to a surface monitoring command center.

---

## 🏗️ 2. System Architecture

                SURFACE MONITORING STATION
          ┌─────────────────────────────────────┐
          │  Surface Gateway (ESP32 + LoRa)     │
          │  SSD1306 OLED + Wi-Fi Uplink        │
          └──────────────────┬──────────────────┘
                             │ WebSockets / HTTP
                             ▼
          ┌─────────────────────────────────────┐
          │  Cloud Platform & Realtime DB       │
          │  Web Teleoperation & GIS Dashboard  │
          └─────────────────────────────────────┘
                             ▲
                      LoRa 433 MHz RF
               (Subterranean Telemetry Link)
                             │
 ┌───────────────────────────┴───────────────────────────┐
 ▼                                                       ▼
UNDERGROUND FIXED NODES RESCUE ROVER ┌───────────────────────────────┐ ┌───────────────────────────────┐ │ • ESP32 Controller │ │ • ESP32 + TB6612FNG Driver │ │ • SX1278 LoRa (433 MHz) │ │ • 4WD Geared Drive Actuators │ │ • Gas Array (MQ-4, MQ-7) │ │ • Video Inspection Camera │ │ • BME280 (Temp/Hum/Baro) │ │ • Watchdog Fail-Safe (3s Auto)│ │ • Flame Detection Probe │ │ • Section-Level Localization │ └───────────────────────────────┘ └───────────────────────────────┘



---

## 🔌 3. Hardware Pinout & Interfacing

### A. Fixed Node Pinout
| Module / Sensor | ESP32 GPIO | Mode / Protocol | Role |
| :--- | :--- | :--- | :--- |
| **SX1278 LoRa (NSS, RST, DIO0)**| `GPIO 5, 14, 2` | SPI Bus | 433 MHz Subterranean Long-Range RF |
| **MQ-4 Methane Sensor** | `GPIO 34` | ADC1 Analog In | Combustible Gas Volatility |
| **MQ-7 Carbon Monoxide** | `GPIO 35` | ADC1 Analog In | Toxic CO Gas Ingress |
| **BME280 Sensor (SDA, SCL)** | `GPIO 21, 22` | I2C Protocol | Temperature, Humidity & Barometric Pressure |
| **Optical Flame Sensor** | `GPIO 33` | Digital Input | Rapid Thermal Fire Detection |
| **Siren Buzzer & Status LED** | `GPIO 25, 26` | Digital Output | Local Evacuation Warning |

---

## 📡 4. LoRa Communication Protocol Frame
Telemetry frames are structured as compact ASCII pipe-delimited packets:

```text
NODE_ID | DEV_TYPE | CH4_PPM | CO_PPM | TEMP_C | HUM_PCT | FLAME | BAT_PCT | LOCATION_SECTION | RISK_STATUS | SEQ_NUM


🛑 5. Safety & Communication Watchdog Failsafe
To prevent runaway robotics in unmapped underground shafts:

The rover firmware implements an Active Hardware Watchdog.
If valid LoRa keep-alive packets cease from the surface station for $> 3000\text{ ms}$, the motor driver STBY and PWM lines are pulled LOW immediately.


🧠 6. AI Hazard Classification & Vision Detection
Multi-Sensor Explainable Risk Assessment
The Python AI engine analyzes telemetry matrices to generate explainable risk indices:

python
# Run the local hazard classifier:
python3 ai/hazard_classifier.py
Vision-Based Human Presence Verification

python
# Run Rover Camera Human Detection Stream:
python3 ai/person_detector.py
Output: [ALERT] Possible person detected (89% Confidence) near NODE 03 — Surface Team Verification Required.


🚀 7. Installation & Deployment

1. Flash Firmware (Arduino IDE / PlatformIO)
Flash Fixed Node: firmware/fixed-node/fixed_node.ino
Flash Rescue Rover: firmware/rover/rescue_rover.ino
Flash Surface Gateway: firmware/receiver/surface_gateway.ino

2. Launch Web Dashboard
bash
cd dashboard
# Open index.html in any modern browser or host via local HTTP server
python3 -m http.server 8080



🔬 8. Prototype vs. Industrial Certification Roadmap
Feature Layer	MineGuard AI Laboratory Prototype	Future Certified Industrial Upgrade
Gas Detection	Analog MQ-4 & MQ-7 sensors	Optical NDIR $CH_4$ & Electrochemical $CO$ (ATEX Group I)
Enclosure	3D-printed PETG & Acrylic Rig	Stainless Steel Flameproof / Explosion-Proof ($Ex\text{ }d$)
Localization	Fixed Node RF Proximity (Section-level)	Ultra-Wideband (UWB) Time-of-Flight $\pm 10\text{ cm}$
Underground RF	433 MHz SX1278 Point-to-Point LoRa	Leaky Feeder Coaxial Mesh & Sub-GHz LoRaWAN


