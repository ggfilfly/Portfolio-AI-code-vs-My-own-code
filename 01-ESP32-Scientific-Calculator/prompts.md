# Prompt & Engineering Log — Device 01: ESP32 Scientific Calculator

This log documents the iterative AI-assisted engineering workflow used to build, debug, and upgrade the **ESP32-2432S028R** touchscreen scientific calculator from a basic prototype (`v1.0`) to a fully autonomous, battery-powered graphing suite (`v2.2`).

---

## Phase 1: Baseline Display Calibration & Touchscreen UI (`v1.0`)

* **Prompt 1 (Hardware Setup & Pinout):**
  > *"I have an ESP32-2432S028R (2.8-inch yellow TFT touchscreen board). Give me the exact `User_Setup.h` configuration for `TFT_eSPI` and the separate VSPI pins for the `XPT2046` resistive touch controller."*
  * **Outcome:** Configured `ILI9341_2_DRIVER`, HSPI display pins (`12, 13, 14, 15, 2`), backlight pin `GPIO 21`, and separate VSPI touch pins (`25, 39, 32, 33, 36`).

* **Prompt 2 (Baseline Calculator Firmware):**
  > *"Write a clean Arduino sketch (`01-ai-baseline.ino`) with a `4x5` touchscreen keypad supporting basic arithmetic, `sqrt`, and degree-based `sin`, `cos`, and `tan`."*
  * **Outcome:** Built and verified the initial touchscreen interface and stylus coordinate mapping.

---

## Phase 2: Multi-Screen Architecture & Recursive-Descent Parser (`v2.0` – `v2.2`)

* **Prompt 3 (Multi-Tab Suite & Full Expression Parser):**
  > *"Upgrade the firmware to `v2.0` with a top navigation bar (`CALC` | `GRAPH` | `SOLVER`), a full math expression parser supporting parentheses and operator precedence, a 2D function plotter, and a quadratic equation solver."*
  * **Outcome:** Implemented a recursive-descent parser (`parseExpression`, `parseTerm`, `parsePower`, `parseFactor`) capable of evaluating full formulas such as `2+3*sin(30)` and `(5+3)^2/4`.

* **Prompt 4 (Desmos-Style Split-Screen Graphing & Custom Function Input):**
  > *"Instead of fixed preset functions, let me enter custom formulas with variable `x` like Desmos. Keep `CALC` as a standalone scientific calculator, and give `GRAPH` a split-screen layout with `X/Y` coordinate axes on the left and a dedicated function keypad on the right."*
  * **Outcome:** Redesigned `GRAPH` into a live split-screen plotter with implicit multiplication (`2x`, `2sin(x)`), real-time curve rendering across the viewport, and `Z+` / `Z-` zoom controls.

* **Prompt 5 (Angle Mode Separation — Degrees vs. Radians):**
  > *"In `CALC`, entering `sin(30)` returns `-0.988` because trig functions are evaluated in radians. Make `CALC` evaluate trigonometry in degrees (`sin(30) = 0.5`) while keeping `GRAPH` in radians for smooth Desmos-style curves."*
  * **Outcome:** Added dynamic angle-mode switching (`useRadians = (currentTab == 1)`) inside `evaluateFormula()`.

---

## Phase 3: Autonomous `18650` Power Rail & Physical Switch Integration

* **Prompt 6 (Power Module Identification & Wiring):**
  > *"I have an `18650` battery, a cell holder, and a `2-in-1` black USB-C charging + `5V` boost board. Show me the exact battery terminals (`+` / `-`) vs. the `5V` boost output pads and how to safely solder the leads."*
  * **Outcome:** Soldered the `18650` holder leads to the battery pads (`+`/`-` near the `2R2` inductor) and verified USB-C charging indicators (`LED1–LED4`).

* **Prompt 7 (Board Revision Pinout Verification — `CN1` vs. `P1`):**
  > *"On my dual-USB (Type-C + micro-USB) board revision, the bottom `CN1` connector has `3V3` instead of `5V`. Verify where `VIN` (`5V`) is located on the corner `P1` connector."*
  * **Outcome:** Avoided over-voltaging the `3.3V` rail by routing the `5V` boost output strictly to the corner `P1` connector (`VIN` top pin = red, `GND` bottom pin = black) and insulating unused `TX`/`RX` leads.

* **Prompt 8 (SPDT Rocker Switch & Heat-Shrink Insulation):**
  > *"Help me splice a physical SPDT rocker switch into the `+5V` line between the boost board and `P1`, and insulate the contacts with heat-shrink tubing."*
  * **Outcome:** Cut and tinned the `+5V` lead, soldered it across terminals `1` and `1b` of the rocker switch, insulated both contacts with heat-shrink tubing, and verified full untethered battery operation.
