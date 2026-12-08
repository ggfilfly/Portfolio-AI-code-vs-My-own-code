# AI Prompt Log — Device 04: 4WD Bluetooth Rover

This log documents the iterative prompts used to generate the baseline firmware (`01-ai-baseline.ino`) and identifies the specific technical limitations I plan to resolve in my custom rewrite (`02-my-final-code.ino`).

## Prompt 1: Initial Concept & Serial Motor Control

> Prompt: "Write an Arduino sketch for an Arduino Nano with an L298N motor driver (`ENA` on `D3`, `IN1–IN4` on `D4–D7`, `ENB` on `D9`) and a Bluetooth module on `D10` (RX) and `D11` (TX). Control a 4WD rover via single-character serial commands (`'F'`, `'B'`, `'L'`, `'R'`, `'S'`) with PWM speed control."

* **AI Output Summary:** Generated a single-file sketch using `SoftwareSerial` at `9600` baud, PWM speed outputs (`analogWrite`), and a `switch` statement mapping directional characters to dual-H-bridge pin states.

## Prompt 2: Migration to Dabble Gamepad (Hold-to-Drive Mode)

> Prompt: "Modify the Arduino sketch for the 4WD rover to use the Dabble mobile app (`Gamepad` module) so that the car moves only while a directional button is held down and immediately stops upon release, plus add separate `leftSpeed` and `rightSpeed` variables for motor trim calibration."

* **AI Output Summary:** Replaced manual character parsing with `#include <Dabble.h>` (`Dabble.processInput()` and `GamePad.isUpPressed()` / `Down` / `Left` / `Right`), added automatic `stopMotors()` fallback when all buttons are released, and introduced independent `leftSpeed` / `rightSpeed` PWM variables.

## Known Limitations in AI Baseline (Targets for `02-my-final-code.ino`)

1. **Asymmetric TT Gear Motor Drift:** Even with basic static `leftSpeed` and `rightSpeed` constants, different motor tolerances cause slight lateral drift across varying battery voltages; I plan to implement multi-step speed profiles and fine-tuned deadzone compensation.
2. **Abrupt Full-Torque Starts & Stops:** Instant jumps from `0` to `220` PWM draw high current spikes from the `2× 18650` pack and cause wheel slip; I will write custom non-blocking ramping functions (`millis()` acceleration/deceleration curves).
3. **No Connection-Loss Failsafe:** If the smartphone BLE link drops while a button is held, `GamePad` state can remain latched; I will add a watchdog timeout and custom serial telemetry feedback.

