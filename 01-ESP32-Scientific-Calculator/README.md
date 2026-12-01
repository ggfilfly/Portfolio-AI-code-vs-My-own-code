# Device 01: ESP32 Touchscreen Scientific Calculator (v3.1)

## 🎯 Overview

An autonomous handheld scientific calculator and graphing suite built on the **ESP32-2432S028R** ("Cheap Yellow Display") featuring a **2.8" 320x240 TFT resistive touchscreen** (`ILI9341` + `XPT2046`) operated via stylus and housed in a custom-fitted **120x80x50 mm** enclosure. Powered independently by a rechargeable **18650 Li-Ion battery** with USB-C charging and a physical rocker power switch, it features a recursive-descent math expression parser, a split-screen Desmos-style function plotter with axis-intercept markers, a multi-type equation solver, and a 4-way numeral base converter (`DEC / BIN / OCT / HEX`).

---

## 💡 Hardware & Pinout (`ESP32-2432S028R` Integrated Board)

| Subsystem | Interface | ESP32 GPIO / Connector | Function |
| :--- | :--- | :--- | :--- |
| **TFT Display (`ILI9341`)** | HSPI | `MISO: 12`, `MOSI: 13`, `SCLK: 14`, `CS: 15`, `DC: 2`, `RST: -1` | Driven via `TFT_eSPI` (`ILI9341_2_DRIVER`) |
| **Backlight Control** | Digital | `GPIO 21` | Active `HIGH` display backlight |
| **Touch Controller (`XPT2046`)** | VSPI | `CLK: 25`, `MISO: 39`, `MOSI: 32`, `CS: 33`, `IRQ: 36` | Dedicated SPI bus via `XPT2046_Touchscreen` |
| **Autonomous Power Supply** | 5V Boost + JST `P1` | `P1 Connector (VIN / GND)` | `18650` Li-Ion cell + 2-in-1 USB-C charging & `5V` boost board + SPDT rocker switch |
| **Enclosure** | Custom Cutout | `120 x 80 x 50 mm` ABS Case | Flush-mounted touchscreen bezel, side USB-C charging port & power switch |

---

## 📁 Files in This Module

* [`01-ai-baseline.ino`](./01-ai-baseline.ino) — Initial AI-generated touchscreen UI (`4x5` keypad, basic arithmetic, trigonometry in degrees, `sqrt`).
* [`02-multimode-desmos-suite-v2.2.ino`](./02-multimode-desmos-suite-v2.2.ino) — Multi-screen suite (`CALC` / `GRAPH` / `SOLVER`) with a recursive-descent parser, split-screen Desmos-style live plotter, and degree/radian mode switching.
* [`03-modified-finished-version-v3.ino`](./03-modified-finished-version-v3.ino) — **Finished Autonomous Release (v3.1):** adds 4-mode `BASE` converter (`DEC / BIN / OCT / HEX` with `A–F` keyboard), enhanced coordinate grid with X/Y-axis intercept markers, expanded `SOLVER` (linear, exponential, and power equations), and full integration into the `18650`-powered handheld enclosure.
* [`prompts.md`](./prompts.md) — Complete engineering prompt log documenting firmware evolution, hardware debugging, autonomous `18650` power integration, and enclosure assembly.
