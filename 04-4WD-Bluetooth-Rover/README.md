# Device 04: 4WD Bluetooth Rover

## 🎯 Overview

A dual-deck 4WD robotic rover controlled via smartphone BLE gamepad, built to explore dual H-bridge power electronics, serial wireless communication, and differential steering kinematics (`Forward`, `Backward`, `Tank Left`, `Tank Right`, and `Auto-Stop on Release`).

## 🔌 Wiring & Pinout (Arduino Nano)

| Component | Module Pin | Arduino Nano Pin | Function |
| :--- | :--- | :--- | :--- |
| **L298N Motor Driver** | `ENA` | `D3` (PWM) | Left-side motors speed control |
| | `IN1` / `IN2` | `D4` / `D5` | Left-side motors direction |
| | `IN3` / `IN4` | `D6` / `D7` | Right-side motors direction |
| | `ENB` | `D9` (PWM) | Right-side motors speed control |
| | `+12V` / `GND` | `2× 18650` Pack (`7.4–8.4V`) | Main motor & onboard `5V` logic power |
| **BLE Serial Module** | `VCC` | `5V` | Transceiver power |
| | `GND` | `GND` | Common ground |
| | `TXD` | `D10` (`SoftwareSerial RX`) | Incoming gamepad data (`9600` baud) |
| | `RXD` | `D11` (`SoftwareSerial TX`) | Outgoing serial line |

## 📁 Files in This Module

* [`01-ai-baseline.ino`](01-ai-baseline.ino) — Initial AI-generated code (L298N dual-channel PWM drive, Dabble BLE Gamepad hold-to-move control, and static left/right speed trim).
* [`prompts.md`](prompts.md) — Exact prompt log used to generate and refine the baseline prototype.
* `02-my-final-code.ino` *(Coming in December)* — Custom rewrite with smooth `millis()` acceleration ramps, multi-gear speed modes, fine-tuned motor trim calibration, and connection-loss failsafe.

