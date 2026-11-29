# Device 01: ESP32 Touchscreen Scientific Calculator (`v2.2`)

## 🎯 Overview
An autonomous handheld scientific calculator and graphing suite built on the **ESP32-2432S028R** ("Cheap Yellow Display") featuring a **2.8" `320x240` TFT resistive touchscreen** (`ILI9341` + `XPT2046`) operated via stylus. Powered independently by a rechargeable **`18650` Li-Ion battery** with a physical power switch, it features a recursive-descent math expression parser, a split-screen Desmos-style function plotter, and a quadratic equation solver.

---

## 🔌 Hardware & Pinout (`ESP32-2432S028R` Integrated Board)

| Subsystem | Interface | ESP32 GPIO / Connector | Function |
| :--- | :--- | :--- | :--- |
| **TFT Display (`ILI9341`)** | HSPI | `MISO: 12`, `MOSI: 13`, `SCLK: 14`, `CS: 15`, `DC: 2`, `RST: -1` | Driven via `TFT_eSPI` (`ILI9341_2_DRIVER`) |
| **Backlight Control** | Digital | `GPIO 21` | Active `HIGH` display backlight |
| **Touch Controller (`XPT2046`)** | VSPI | `CLK: 25`, `MISO: 39`, `MOSI: 32`, `CS: 33`, `IRQ: 36` | Dedicated SPI bus via `XPT2046_Touchscreen` |
| **Autonomous Power Supply** | `5V` Boost + JST `P1` | `P1` Connector (`VIN` / `GND`) | `18650` Li-Ion cell + `2-in-1` USB-C charging & `5V` boost board + SPDT rocker switch |

---

## 📂 Files in This Module

* [`01-ai-baseline.ino`](./01-ai-baseline.ino) — Initial AI-generated touchscreen UI (`4x5` keypad, basic arithmetic, trigonometry in degrees, `sqrt`).
* [`02-multimode-desmos-suite-v2.2.ino`](./02-multimode-desmos-suite-v2.2.ino) — Multi-screen suite (`CALC` / `GRAPH` / `SOLVER`) with a recursive-descent parser, split-screen Desmos-style live plotter, and degree/radian mode switching.
* [`prompts.md`](./prompts.md) — Complete engineering prompt log documenting firmware evolution, hardware debugging, and autonomous `18650` power integration.
* `03-my-final-code.ino` *(Coming in December)* — Custom C++ rewrite from scratch to solidify `TFT_eSPI` and parser architecture.
