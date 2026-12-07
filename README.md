# Affordable Smart Home Automation & Energy-Saving System Using IoT

**Course:** B.Tech 1st Year — Computer Science & Engineering (Section B2)  
**Lab:** Innovation & Design Thinking Lab (AID151) | **Session:** 2026–2027  
**Institution:** Greater Noida Institute of Technology (GNIOT), Greater Noida (Affiliated to AKTU, Lucknow)  
**Project Mentor:** Mrs. Vivekta Singh (Assistant Professor, CSE Department)

---

## Live Interactive Dashboard
- **Web Digital Twin:** https://t4rxng.github.io/Smart-Home-Automation-IoT/

---

## Project Overview
Residential homes and hostel rooms experience daily electricity wastage when lights, ceiling fans, and study outlets are left switched on in empty rooms. Conventional Passive Infrared (PIR) motion sensors fail in study environments because they only detect large walking movements and cut off power when a student sits quietly studying.

This project uses an **ESP32 microcontroller**, an **HLK-LD2410C 24GHz mmWave human presence radar**, and a **CW-020 relay module** to detect both movement and sub-millimeter chest micro-motions caused by breathing—eliminating false power shutoffs while disconnecting idle loads automatically when the room is empty.

---

## Hardware Pin Mapping
| Component | Module Pin | ESP32 / Breadboard Pin | Function |
| :--- | :--- | :--- | :--- |
| **HLK-LD2410C 24GHz Radar** | `VCC` / `GND` | `3.3V` / `GND` | Regulated 3.3V Power |
| **HLK-LD2410C 24GHz Radar** | `OUT` | `GPIO 27` (`INPUT_PULLDOWN`) | `HIGH` = Occupied |
| **CW-020 Relay Module** | `VCC` / `GND` | `3.3V` / `GND` | 3.3V Control Supply |
| **CW-020 Relay Module** | `IN` | `GPIO 26` (`OUTPUT`) | Load Switching Control |
| **Green Room Load LED** | `+` / `-` | `GPIO 26` / `GND` | Visual Load Indicator |
| **Touch Override Wire** | Signal | `GPIO 4` (`TOUCH_PIN`) | Capacitive Manual Toggle |

---

## Team Members (CSE Section B2)
1. **Tarang Sharma** (B2-57, `2601824`)
2. **Kashish Gupta** (B2-27, `2601256`)
3. **Pushpendra Singh** (B2-41, `2601817`)
4. **Richa Kumari** (B2-43, `2600640`)
5. **Vaibhav Kumar Singh** (B2-59, `2602056`)
6. **Aradhya Gupta** (B2-15, `2601838`)
