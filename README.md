# ❤️ PulseGuard: IoT-Based Heart Rate and Oxygen ($\text{SpO}_2$) Monitoring System

An embedded systems project built on the **NXP LPC2148 (ARM7TDMI-S)** microcontroller that continuously measures a person's **Heart Rate (BPM)** and **Blood-Oxygen Saturation ($\text{SpO}_2$)** using a **MAX30102** optical sensor, displays real-time vitals on a **16×2 LCD**, triggers a local **buzzer alert** when readings cross predefined safe thresholds, and uploads telemetry over Wi-Fi to the **ThingSpeak IoT Cloud** via an **ESP-01** module. A keypad-driven, interrupt-triggered **Settings Menu** lets users customize safe limits and cloud upload intervals on-site — all stored safely in an external **SPI EEPROM**.

---

## 📑 Table of Contents

1. [Project Overview / Purpose](#-project-overview--purpose)
2. [Features and Functionality](#-features-and-functionality)
3. [Repository Structure](#-repository-structure)
4. [System Architecture (Block Diagram)](#-system-architecture-block-diagram)
5. [Flow Chart](#-flow-chart)
6. [Hardware Details](#-hardware-details)
7. [Pin Mapping](#-pin-mapping)
8. [Software Setup & Build Instructions](#-software-setup--build-instructions)
9. [Settings Menu — Usage Guide](#-settings-menu--usage-guide)
10. [Testing Instructions](#-testing-instructions)
11. [Troubleshooting Guidelines](#-troubleshooting-guidelines)
12. [Real-Time Use Cases](#-real-time-use-cases)
13. [Application Screenshots / Results](#-application-screenshots--results)
14. [Project Submission Checklist](#-project-submission-checklist)
15. [Author](#-author)

---

## 🎯 Project Overview / Purpose

### Objective
Manual vital checks are periodic and easily delayed when a patient's heart rate or blood-oxygen level drops unexpectedly. This project implements a **low-cost, standalone IoT health-monitoring prototype** that continuously acquires Red and Infrared (IR) photoplethysmography signals, computes heart rate and $\text{SpO}_2$, raises an immediate local alarm on abnormal readings, and logs historical trends to the **ThingSpeak** cloud for remote supervision.

### Problem Addressed
- Delayed detection of bradycardia, tachycardia, or hypoxemia ($\text{SpO}_2$ drop) during routine monitoring.
- Loss of configured safe-limit thresholds whenever a standalone monitor experiences a power cut.
- Need for an intuitive, PC-free interface to update patient safe limits and cloud reporting intervals directly on the device.

### Scope
The system is a **single-node IoT health monitor** that:
- Streams **500 Red and IR optical samples** over a **5-second acquisition window** ($100\text{ Hz}$) from a **MAX30102** sensor over $\text{I}^2\text{C}0$.
- Verifies finger presence (`mean IR > 10000`) before computing **Heart Rate ($\text{BPM}$)** via IR valley detection and **$\text{SpO}_2$ ($\%$)** via the Red/IR ratio-of-ratios formula ($\text{SpO}_2 = 104 - 17R$).
- Displays live readings (`HR:xx SpO2:yy%`) and health status (`Normal` / `ABNORMAL`) on a **16×2 HD44780 LCD**.
- Activates a **GPIO buzzer alarm** immediately whenever $\text{HR} < \text{HR}_{\min}$, $\text{HR} > \text{HR}_{\max}$, or $\text{SpO}_2 < \text{SpO}_{2,\min}$.
- Stores user-configured safe limits and upload intervals in an external **25LC512 SPI EEPROM** with boot-time validation and automatic factory-default recovery.
- Uses a hardware **1-second Timer1 interrupt tick** to schedule non-blocking HTTP uploads to **ThingSpeak** through an **ESP-01 (ESP8266)** Wi-Fi module on UART0.
- Provides an interrupt-driven **Settings Menu** (`EINT0` push-switch + 4×4 matrix keypad) to adjust thresholds and upload intervals at runtime.

**Out of scope (by design, for this prototype):** clinical/medical certification, multi-patient wireless mesh networking, and battery power management.

---

## ✨ Features and Functionality

| Feature | Description |
|---|---|
| **Continuous HR & $\text{SpO}_2$ Sensing** | Acquires 500 Red + IR samples at $100\text{ Hz}$ from the MAX30102 over $\text{I}^2\text{C}0$ with automatic `"Place Finger"` detection. |
| **Live 16×2 LCD Feedback** | Shows boot splash, loaded EEPROM limits, Wi-Fi status, live `HR:xx SpO2:yy%`, `Normal` / `ABNORMAL` alerts, and cloud upload status. |
| **Local Threshold Buzzer Alert** | Sounds an audible alarm immediately when HR or $\text{SpO}_2$ crosses the configured safe limits. |
| **Persistent Settings (25LC512 SPI EEPROM)** | Saves $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and upload interval across power cycles with automatic default restoration if blank/corrupt. |
| **Interrupt-Driven Keypad Menu** | Pressing the **EINT0** push-switch queues the configuration menu (`1.HR`, `2.SpO2`, `3.Time`, `D.Exit`) using the 4×4 matrix keypad. |
| **ThingSpeak Cloud Telemetry** | Connects to $2.4\text{ GHz}$ Wi-Fi via the **ESP-01** module over UART0 AT commands and logs `field1` (Heart Rate) and `field2` ($\text{SpO}_2$). |
| **Hardware-Timed Upload Scheduler** | Uses a **Timer1** 1-second interrupt counter (`elapsed_seconds`) so cloud uploads occur accurately without blocking sensor sampling. |
| **Defensive Firmware Design** | Implements $\text{I}^2\text{C}$/SPI timeouts, a bounded NUL-terminated UART0 RX buffer, short ISRs, and EEPROM Write-In-Progress (WIP) polling. |
| **Serial Programming Interface** | A DB-9 / USB-UART connector on UART0 is used with **Flash Magic** to program the LPC2148 board. |

---

## 📁 Repository Structure

```text
PulseGuard/
│
├── README.md                                       # Complete project documentation
├── .gitignore                                      # Ignores Keil build artifacts (*.o, *.crf, *.axf, *.hex)
├── docs/
│   └── images/
│       ├── blockdiagram.jpeg                       # System architecture block diagram
│       ├── flowchart.jpeg                          # Monitoring workflow flowchart
│       ├── stepwise_output.png                     # Combined step-by-step LCD execution output
│       └── thingspeak_graph.jpeg                   # ThingSpeak Field 1 & Field 2 dashboard charts
│
└── firmware/
    ├── main_pg.c                                   # Boot sequence, super-loop scheduler, upload timing
    ├── MAX.c                                       # MAX30102 driver, 5 s FIFO acquisition, HR/SpO2 DSP, buzzer alert
    ├── menu_pg.c                                   # EINT0-triggered keypad settings menu & display()
    ├── esp01.c                                     # ESP-01 AT-command driver, Wi-Fi join, ThingSpeak HTTP GET
    ├── uart0.c                                     # UART0 init, RX interrupt buffer, UART0_RxContains()
    ├── i2c.c                                       # I2C0 master driver with status checks and timeouts
    ├── spi.c                                       # SPI0 master driver
    ├── spi_eeprom.c                                # 25LC512 byte read/write with WIP polling
    ├── lcd.c                                       # 16×2 HD44780 8-bit LCD driver
    ├── kpm.c                                       # 4×4 matrix keypad scan, debounce, ReadNum()
    ├── Timer1.c                                    # 1-second hardware timer tick (elapsed_seconds)
    ├── interrupt_pg.c                              # EINT0 external interrupt setup & ISR (menu_request)
    ├── delay.c                                     # Blocking millisecond/microsecond delays
    ├── project_pg.h                                # Shared types, state variables, function prototypes
    ├── all_defines.h                               # Centralized pin map, EEPROM addresses, default limits
    ├── Startup.s                                   # ARM7 startup, vector table, PLL clock setup
    └── MajorProject.uvproj / .sct                  # Keil µVision project & scatter-load files
```

### Key Files at a Glance
| File | Why it matters |
|---|---|
| `main_pg.c` | The main coordinator — initializes peripherals, loads EEPROM settings, connects Wi-Fi, runs the monitoring loop, and triggers scheduled uploads. |
| `MAX.c` | Handles MAX30102 initialization, reads 500 Red/IR FIFO samples, detects finger presence, calculates BPM & $\text{SpO}_2$, and drives the alert buzzer. |
| `menu_pg.c` | Implements the keypad configuration menu to edit and validate $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and upload interval. |
| `esp01.c` | Manages AT commands, Wi-Fi connection (`AT+CWJAP`), and HTTP GET uploads to ThingSpeak (enter your Wi-Fi & API key here). |
| `spi_eeprom.c` | Reads and writes non-volatile configuration bytes to the 25LC512 EEPROM with Write-In-Progress polling. |
| `Timer1.c` | Generates the accurate 1-second system tick used for non-blocking ThingSpeak upload scheduling. |
| `all_defines.h` | Single configuration header containing every LPC2148 pin assignment, EEPROM address, and safe-limit constant. |

---

## 🧩 System Architecture (Block Diagram)

![System Architecture Block Diagram](docs/images/blockdiagram.jpeg)

The system architecture diagram is included at [docs/images/blockdiagram.jpeg](docs/images/blockdiagram.jpeg).

**Signal flow:**
- **Inputs** → **MAX30102** optical pulse-oximeter sensor ($\text{I}^2\text{C}0$), **Push-Switch** (`EINT0` menu trigger), **4×4 Matrix Keypad** (`GPIO` limit entry), and stored threshold parameters from the **25LC512 SPI EEPROM** (`SPI0`).
- **Processing (`LPC2148 ARM7TDMI-S`)** → runs at $\text{CCLK} = 60\text{ MHz}$ ($\text{PCLK} = 15\text{ MHz}$); collects 500 Red/IR samples over 5 s, filters and calculates Heart Rate ($\text{BPM}$) and $\text{SpO}_2$ ($\%$), compares values against EEPROM safe limits, manages the 1-second Timer1 upload deadline, and formats AT commands.
- **Outputs** → **16×2 HD44780 LCD** (live vitals, status, and menu UI), **Piezo Buzzer** (`GPIO` audible alarm on abnormal readings), and **ESP-01 Wi-Fi Module** (`UART0` HTTP telemetry to the **ThingSpeak Cloud** for remote viewing on Laptop/Mobile).

---

## 🔄 Flow Chart

End-to-end process flow of system initialization, EEPROM threshold loading, continuous finger/vital monitoring, abnormal alerting, and ThingSpeak cloud reporting:

![PulseGuard Monitoring Workflow Flowchart](docs/images/flowchart.jpeg)

The monitoring workflow flowchart is included at [docs/images/flowchart.jpeg](docs/images/flowchart.jpeg).

**Data movement summary:**
1. **Boot & Init** → `Startup.s` locks PLL to $60\text{ MHz}$; `main_pg.c` initializes $\text{I}^2\text{C}0$, SPI0, LCD, Keypad, UART0, EINT0, Timer1, and the MAX30102 sensor.
2. **Load Settings** → `load_settings()` reads 5 bytes from the 25LC512 EEPROM (`0x0000–0x0004`) and displays the active limits on the LCD.
3. **Wi-Fi Join** → `esp01_connectAP()` verifies AT communication and connects the ESP-01 to the configured $2.4\text{ GHz}$ Wi-Fi network.
4. **Menu Check** → If `menu_request` was triggered by the EINT0 switch, `settings_menu()` lets the user update limits via keypad and commits them to EEPROM.
5. **Sample & Compute** → `maxsensorread()` collects 500 Red/IR samples ($100\text{ Hz}$); if `mean(IR) > 10000`, `calculate_heart_rate()` and `calculate_spo2()` compute BPM and $\text{SpO}_2\%$.
6. **Alert & Cloud Upload** → LCD updates with `HR` and `SpO2`; any out-of-range reading turns on the buzzer (`ABNORMAL`). When `elapsed_seconds >= next_upload`, `esp01_sendToThingspeak()` pushes the values to ThingSpeak.

---

## 🔧 Hardware Details

| Component | Quantity | Role in the System | Notes |
|---|---|---|---|
| **LPC2148 (ARM7TDMI-S) Dev Board** | 1 | Core microcontroller — runs all firmware logic | Vector India ARM7 board; $F_{\text{OSC}} = 12\text{ MHz}$, $\text{CCLK} = 60\text{ MHz}$, $\text{PCLK} = 15\text{ MHz}$ |
| **MAX30102 Pulse-Oximeter Sensor** | 1 | Captures Red + IR PPG optical samples | $\text{I}^2\text{C}0$ interface at $100\text{ kHz}$, 7-bit address `0x57` |
| **16×2 Character LCD (JHD 162A)** | 1 | Displays vitals, status, Wi-Fi state, and menus | HD44780 controller in 8-bit parallel mode |
| **4×4 Matrix Keypad** | 1 | Enters numeric threshold limits and menu choices | Connected to Port 1 (`P1.16–P1.23`) |
| **Push-Button Switch** | 1 | Requests the runtime settings menu | Wired to `P0.16` (`EINT0`, falling-edge triggered) |
| **25LC512 (AT25LC512) SPI EEPROM** | 1 | Non-volatile storage ($64\text{ KB}$) for safe limits | `SPI0` master mode, manual chip select on `P0.7` |
| **ESP-01 (ESP8266) Wi-Fi Module** | 1 | Sends HTTP GET telemetry to ThingSpeak | `UART0` at $9600\text{ baud}$; requires stable $3.3\text{ V}$ supply ($\sim 300\text{ mA}$ peaks) |
| **Piezo Buzzer** | 1 | Audible alert when readings cross safe limits | Active-high output on `P0.20` |
| **DB-9 / USB-UART Cable & Supply** | 1 | Programs LPC2148 via Flash Magic + powers board | $5\text{ V}$ regulated DC adapter |

---

## 🔌 Pin Mapping

Sourced from `all_defines.h`:

| Peripheral | Function | MCU Pin(s) | Notes |
|---|---|---|---|
| **ESP-01 Wi-Fi** | UART0 TXD0 / RXD0 | `P0.0` / `P0.1` | Cross TX $\leftrightarrow$ RX to ESP-01, $9600\text{-8-N-1}$ |
| **MAX30102 Sensor** | $\text{I}^2\text{C}0$ SCL0 / SDA0 | `P0.2` / `P0.3` | $100\text{ kHz}$ (`I2SCLL = I2SCLH = 75` @ $15\text{ MHz}$ PCLK) |
| **25LC512 EEPROM** | SPI0 SCK0 / MISO0 / MOSI0 | `P0.4` / `P0.5` / `P0.6` | Master mode, $\approx 1.07\text{ MHz}$ |
| **25LC512 EEPROM** | Chip Select ($\overline{\text{CS}}$) | `P0.7` | GPIO output, active low |
| **16×2 LCD** | Data Bus (D0–D7) | `P0.8` – `P0.15` | 8-bit parallel data interface |
| **Menu Switch** | External Interrupt (`EINT0`) | `P0.16` | Falling-edge interrupt (VIC channel 14) |
| **16×2 LCD** | Read/Write (`RW`) | `P0.18` | Held low (write mode) |
| **Alert Buzzer** | Buzzer Control | `P0.20` | GPIO output, active high |
| **16×2 LCD** | Register Select (`RS`) / Enable (`EN`) | `P0.22` / `P0.23` | Control signals |
| **4×4 Keypad** | Rows (`R1–R4`) | `P1.16` – `P1.19` | GPIO outputs |
| **4×4 Keypad** | Columns (`C1–C4`) | `P1.20` – `P1.23` | GPIO inputs |

---

## 🛠️ Software Setup & Build Instructions

**Tools required:**
- **MCU:** NXP LPC2148 (ARM7TDMI-S)
- **IDE / Toolchain:** Keil µVision (ARM MDK) — `MajorProject.uvproj` & `MajorProject.sct` included
- **Flash Utility:** Flash Magic (via DB-9 / USB-UART on UART0)
- **Language:** Embedded C
- **Cloud & Network:** Free ThingSpeak account (Field 1 = `Heart Rate`, Field 2 = `SpO2`) + $2.4\text{ GHz}$ Wi-Fi network

**Steps:**
1. Clone or extract this repository (`PulseGuard/`).
2. Open `firmware/MajorProject.uvproj` in **Keil µVision**.
3. Open `firmware/esp01.c` and replace the placeholder credentials with your own:
   ```c
   #define WIFI_SSID             "YOUR_WIFI_NAME"
   #define WIFI_PASSWORD         "YOUR_WIFI_PASSWORD"
   #define THINGSPEAK_WRITE_KEY  "YOUR_THINGSPEAK_WRITE_API_KEY"
   ```
   > ⚠️ **Security Note:** Never commit real Wi-Fi passwords or API keys to a public repository. Keep `*.hex` and `*.axf` ignored in `.gitignore` as they embed these strings in plain text.
4. Ensure your **ESP-01** module is configured to $9600\text{ baud}$ (if new at $115200$, run `AT+UART_DEF=9600,8,1,0,0` once via a serial terminal).
5. Verify *Target Options* $\rightarrow$ *Xtal* is **`12.0 MHz`** and *Create HEX File* is checked, then click **Project** $\rightarrow$ **Rebuild all target files** to generate `MajorProject.hex`.
6. Put the LPC2148 board into **ISP mode** (disconnect ESP-01 TX/RX if needed while flashing), select `LPC2148` and `12 MHz` in **Flash Magic**, and flash `MajorProject.hex`.
7. Return the ISP switch to **Run mode** and press **Reset**.

**Default Thresholds (stored in 25LC512 EEPROM):**

| Address | Parameter | Default | Valid Range |
|---|---|---|---|
| `0x0000` | HR Minimum (`HR Min`) | `50` BPM | $30 - 200\text{ BPM}$ |
| `0x0001` | HR Maximum (`HR Max`) | `120` BPM | $> \text{HR Min}$ and $\le 220\text{ BPM}$ |
| `0x0002` | $\text{SpO}_2$ Minimum (`SpO2 Min`) | `92` % | $70 - 100\%$ |
| `0x0003–0x0004` | Upload Interval (LSB/MSB) | `20` s | $15 - 3600\text{ s}$ |

---

## 👨‍💼 Settings Menu — Usage Guide

1. Press the **Menu Push-Switch** (`P0.16` / `EINT0`) at any time — the request flag is latched immediately and the menu opens as soon as the current 5-second sampling window finishes.
2. Choose an option on the LCD (`1.HR 2.SpO2 / 3.Time D.Exit`):
   - **`1`** $\rightarrow$ *HR Limits* — enter `HR Min` ($30\text{–}200$), then `HR Max` ($> \text{HR Min}$ up to $220$). Saved to EEPROM `0x0000–0x0001`.
   - **`2`** $\rightarrow$ **$\text{SpO}_2$ Limit** — enter `SpO2 Min` ($70\text{–}100\%$). Saved to EEPROM `0x0002`.
   - **`3`** $\rightarrow$ *Upload Time* — enter `Upload sec` ($15\text{–}3600\text{ s}$). Saved to EEPROM `0x0003–0x0004`.
   - **`D`** $\rightarrow$ *Exit* — displays the updated settings (`H:xx-yy S:zz / Upload:wws`), resets the upload timer, and resumes monitoring.
3. While typing any number on the 4×4 keypad:
   - **`0–9`** enters digits (up to 4 digits, echoed on line 2).
   - **`*`** acts as backspace.
   - **`=`** confirms the entry.
4. Invalid entries show `Invalid Value` / `Invalid SpO2` / `15..3600 sec` without overwriting stored EEPROM data.

---

## 🧪 Testing Instructions

### Test Setup
1. Flash `MajorProject.hex` onto the LPC2148 board and wire the MAX30102 ($\text{I}^2\text{C}0$), ESP-01 (`UART0`), 25LC512 (`SPI0`), LCD, keypad, buzzer, and EINT0 switch per the [Pin Mapping](#-pin-mapping).
2. Power on the board and confirm `PulseGuard / Starting...` followed by the EEPROM limits (`H:50-120 S:92 / Upload:20s`).
3. Confirm `ESP AT Test` $\rightarrow$ `Connecting WiFi` $\rightarrow$ `WiFi Ready`.

### Test Case Matrix

| # | Test Case | Steps | Expected Result |
|---|---|---|---|
| 1 | Boot & EEPROM load | Power on the board | LCD shows `PulseGuard / Starting...` then `H:50-120 S:92 / Upload:20s` |
| 2 | Wi-Fi handshake | Observe startup after EEPROM display | LCD progresses `ESP AT Test` $\rightarrow$ `Connecting WiFi` $\rightarrow$ `WiFi Ready` |
| 3 | No finger check | Leave sensor uncovered | LCD displays `Place Finger`; buzzer remains OFF |
| 4 | Normal reading | Place fingertip gently on MAX30102 for ~5 s | LCD displays `HR:xx SpO2:yy%` and `Normal` on line 2; buzzer OFF |
| 5 | Abnormal alert | Trigger reading outside limits (e.g., $\text{HR} < 50$ or $\text{SpO}_2 < 92\%$) | LCD shows `ABNORMAL` on line 2 and piezo buzzer sounds continuously |
| 6 | Cloud upload | Wait for upload interval (default 20 s) with valid reading | LCD shows `Uploading....` $\rightarrow$ `DATA SENT` / `Upload OK`; points appear on ThingSpeak |
| 7 | Settings menu & persistence | Press EINT0 switch $\rightarrow$ `1` $\rightarrow$ set HR limits $\rightarrow$ `D` $\rightarrow$ **power-cycle** | New limits apply immediately and persist after reset |
| 8 | Input validation | Enter `HR Max <= HR Min` or upload interval `< 15 s` | LCD displays `Invalid Value` / `15..3600 sec` and rejects input |
| 9 | Sensor disconnect | Unplug MAX30102 SDA/SCL | LCD displays `MAX30102 Not Found` and retries initialization |

---

## 🩹 Troubleshooting Guidelines

| Symptom | Likely Root Cause | Resolution |
|---|---|---|
| `ESP Not Found` | No reply to `AT` | Verify TX/RX crossover (`P0.0` $\leftrightarrow$ RX, `P0.1` $\leftrightarrow$ TX), stable $3.3\text{ V}$ supply, `CH_PD` HIGH, and $9600\text{ baud}$ config. |
| `WiFi Error` | AP join timed out ($> 20\text{ s}$) | Confirm $2.4\text{ GHz}$ Wi-Fi band (ESP-01 does not support $5\text{ GHz}$) and check `WIFI_SSID` / `WIFI_PASSWORD` in `esp01.c`. |
| `TCP Error` / `Send Error` | Socket open or HTTP GET failed | Ensure internet access on the router (no captive portal) and add a bulk capacitor across the ESP-01 $3.3\text{ V}$ rail. |
| `Check Channel` | HTTP sent but no `200 OK` | Check `THINGSPEAK_WRITE_KEY` and ensure upload interval is $\ge 15\text{ s}$ (ThingSpeak free-tier rate limit). |
| `MAX30102 Not Found` | $\text{I}^2\text{C}$ NACK at `0x57` | Check `P0.2` (SCL) and `P0.3` (SDA) wiring, pull-ups, and $3.3\text{ V}$ sensor power. |
| Stuck on `Place Finger` | `mean(IR) <= 10000` | Cover the MAX30102 optical window fully with your fingertip and shield from strong ambient light. |
| `Reading Unstable` | Finger movement or excessive pressure | Hold the finger still with gentle, steady pressure for a full 5-second window. |
| Menu opens after a few seconds | Cooperative scheduling by design | The EINT0 flag is serviced right after the active 5-second FIFO sampling window finishes. |

---

## 🌍 Real-Time Use Cases

1. **Home Patient & Elderly Care** — Continuous bedside heart-rate and oxygen monitoring with immediate local buzzer alerts and remote family visibility on ThingSpeak.
2. **Post-Operative & Quarantine Recovery** — Tracks $\text{SpO}_2$ trends over time to catch silent hypoxemia early without constant manual spot-checks.
3. **Clinics & Rural Health Centers** — Low-cost vital signs station with configurable per-patient alert thresholds stored in non-volatile memory.
4. **Fitness & Altitude Acclimatization** — Monitors resting heart rate and blood oxygen saturation recovery after exertion.
5. **Embedded Systems & IoT Teaching Aid** — Demonstrates $\text{I}^2\text{C}$ optical sensing, DSP peak/ratio algorithms, SPI EEPROM persistence, external interrupts, hardware timers, and AT-command cloud telemetry on ARM7.

---

## 📸 Application Screenshots / Results

### 1. Step-by-Step Hardware Execution Output

The composite below shows the actual LCD output stages captured on the LPC2148 development board from power-on boot through Wi-Fi setup, finger detection, abnormal threshold alerting, and ThingSpeak cloud upload confirmation:

![Step-by-step hardware execution output](docs/images/stepwise_output.png)

The step-by-step LCD output composite is included at [docs/images/stepwise_output.png](docs/images/stepwise_output.png).

### 2. ThingSpeak Cloud Dashboard Charts

Live telemetry logged to ThingSpeak (`Field 1 = Heart Rate`, `Field 2 = SpO2`) viewed remotely on mobile:

![ThingSpeak Dashboard Charts](docs/images/thingspeak_graph.jpeg)

The ThingSpeak dashboard charts screenshot is included at [docs/images/thingspeak_graph.jpeg](docs/images/thingspeak_graph.jpeg).

### 🗺️ Visual Validation Reference

| Screen / Chart | System State |
|---|---|
| **1 — Boot Splash** | Power-on initialization (`PulseGuard / Starting...`) |
| **2 — EEPROM Limits** | Saved thresholds loaded (`H:50-120 S:92 / Upload:20s`) |
| **3 — ESP AT Test** | UART0 AT handshake with ESP-01 Wi-Fi module |
| **4 & 5 — Wi-Fi Connect** | Associating with AP (`Connecting WiFi` $\rightarrow$ `WiFi Ready`) |
| **6 — Standby Prompt** | Waiting for fingertip placement (`Place Finger`) |
| **7 — Abnormal Alert** | Limit breach (`HR:49 SPO2:87% / ABNORMAL`) + active buzzer |
| **8 — Cloud Upload** | ThingSpeak HTTP GET confirmed (`DATA SENT`) |
| **ThingSpeak Field 1 & 2** | Remote time-stamped Heart Rate ($\text{BPM}$) and $\text{SpO}_2$ ($\%$) graphs |

---

## ✅ Project Submission Checklist

- [x] Project implemented and tested on LPC2148 hardware within the assigned schedule.
- [x] Repository includes all Embedded C source files (`.c` / `.h`) and Keil µVision project files (`.uvproj` / `.sct`).
- [x] System architecture block diagram and monitoring workflow flowchart included.
- [x] Hardware step-by-step LCD captures and ThingSpeak cloud dashboard charts included.
- [x] `README.md` complete with overview, features, pin mapping, setup, menu guide, testing, troubleshooting, and results.
- [x] Sensitive Wi-Fi credentials and ThingSpeak API keys masked before pushing to GitHub.

---

## 👤 Author

- **Student Name:** *Shaik Peeran Babu*
- **Programme:** *Vector India — Embedded Systems Programme (ARM7 LPC2148)*

---

## 📄 License

This project is submitted as part of an academic embedded systems course assignment (MIT License).
