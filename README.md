# ORBITRA'26 – ESP32-Based CubeSat Prototype

A hands-on CubeSat prototype developed during **ORBITRA'26**, organized by the Drone & IoT Club, Madan Mohan Malaviya University of Technology (MMMUT).

This project involved building and assembling a physical ESP32-based CubeSat prototype, integrating sensors, implementing embedded communication, and exploring telemetry visualization.

## 🚀 Project Overview

The prototype demonstrates an embedded telemetry system using ESP32 microcontrollers and multiple sensor modules to collect environmental, motion, pressure, and location-related data.

The system uses an onboard ESP32 transmitter and a ground-station ESP32 receiver to establish wireless communication.

## 🔧 Hardware Components

| Component | Function |
|---|---|
| ESP32 Development Board | Main microcontroller |
| MPU6050 | Accelerometer and gyroscope |
| BMP280 | Atmospheric pressure and altitude estimation |
| DHT11 | Temperature and humidity measurement |
| NEO-6M GPS | Location and GPS data |
| 2S Li-ion Battery Pack | Power supply |
| 2S BMS | Battery protection |
| LM2596 Buck Converter | Voltage regulation |

## 💻 Technologies Used

- Embedded C/C++
- ESP32
- Arduino IDE
- ESP-NOW communication
- UART and I2C
- NASA Open MCT – Open-source telemetry visualization framework

## ⚙️ System Architecture

1. **Data Acquisition:** Sensor modules collect environmental, motion, pressure, and GPS data.
2. **Data Processing:** The onboard ESP32 reads and processes sensor information.
3. **Wireless Communication:** ESP32 transmitter sends data to the ground-station receiver using ESP-NOW.
4. **Telemetry Visualization:** Telemetry data is used for monitoring and visualization through NASA Open MCT.

## 📂 Repository Structure

```text
ORBITRA/
│
├── Arduino_Code/
│   ├── ESP32_TX.ino
│   ├── ESP32_RX.ino
│   └── RX_MAC_Address.ino
│
├── Telemetry_Bridge/
│   ├── bridge.js
│   ├── package.json
│   └── package-lock.json
│
└── README.md
```

## 👩‍💻 My Contributions

- Built and assembled the physical ESP32-based CubeSat prototype.
- Contributed to ESP32 transmitter and receiver programming.
- Worked on sensor interfacing, hardware integration, and debugging.
- Prepared technical documentation and a presentation explaining component details, ESP32 pin mappings, and hardware connections.
- Worked with telemetry visualization using NASA Open MCT.
- Supported junior participants during hardware assembly and implementation.


## 📌 Project Details

- **Project:** ORBITRA'26 – ESP32-Based CubeSat Prototype
- **Organization:** Drone & IoT Club, MMMUT
- **Role:** Technical Volunteer
- **Duration:** 27–29 October 2026

---

This repository documents my hands-on contributions to the ORBITRA'26 CubeSat prototype, focusing on embedded programming, hardware integration, and telemetry systems.
