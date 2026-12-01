# ❤️ PulseGuard: IoT-Based Heart Rate and Oxygen ($\text{SpO}_2$) Monitoring System

An embedded systems project built on the **NXP LPC2148 (ARM7TDMI-S)** microcontroller that continuously measures a person's **heart rate (BPM)** and **blood-oxygen saturation ($\text{SpO}_2$)** using a **MAX30102** optical pulse-oximeter sensor, displays live vitals on a **16×2 character LCD**, sounds a local **piezo buzzer alert** when readings cross safe thresholds, and transmits telemetry to the **ThingSpeak cloud** over Wi-Fi via an **ESP-01 (ESP8266)** module — with user-configurable safe limits stored persistently in an external **25LC512 SPI EEPROM** and adjustable on site through an interrupt-driven **4×4 matrix keypad menu**.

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
9. [Keypad Configuration Menu — Usage Guide](#-keypad-configuration-menu--usage-guide)
10. [Testing Instructions](#-testing-instructions)
11. [Troubleshooting Guidelines](#-troubleshooting-guidelines)
12. [Real-Time Use Cases](#-real-time-use-cases)
13. [Application Screenshots / Output Results](#-application-screenshots--output-results)
14. [Project Submission Checklist](#-project-submission-checklist)
15. [Author](#-author)

---

## 🎯 Project Overview / Purpose

### Objective

Continuous vital-sign monitoring is essential for early detection of abnormal heart rates or low blood-oxygen levels. This project implements a **standalone, low-cost IoT health-monitoring prototype** on an ARM7 microcontroller that acquires Red and Infrared (IR) photoplethysmography signals, computes heart rate and $\text{SpO}_2$ locally, alerts the user immediately upon threshold violations, and logs time-stamped readings to a cloud dashboard for remote supervision.

### Problem Addressed

- Standalone pulse oximeters display readings locally but provide no remote visibility for caregivers or family members.
- Hardcoded alarm thresholds cannot adapt to different individuals without reprogramming the microcontroller.
- Volatile RAM settings are lost whenever the hardware loses power.

### Scope

The system is a **single-node IoT prototype** that:

- Collects a **5-second sample window ($500\text{ samples}$ at $100\text{ Hz}$)** of Red and IR light intensities from a **MAX30102** sensor over $\text{I}^2\text{C}0$.
- Verifies finger presence ($\text{mean IR} > 10000$) before running valley detection for **Heart Rate (BPM)** and the Red/IR ratio-of-ratios calculation for **$\text{SpO}_2$ ($\%$)**.
- Displays real-time vitals (`HR:xx SpO2:yy%`) and health status (`Normal` / `ABNORMAL`) on a **16×2 HD44780 LCD** (8-bit parallel mode).
- Activates a **GPIO-driven buzzer** (`P0.20`) whenever $\text{HR} < \text{HR}_{\min}$, $\text{HR} > \text{HR}_{\max}$, or $\text{SpO}_2 < \text{SpO}_{2,\min}$.
- Stores safe thresholds and upload intervals in a **25LC512 SPI EEPROM** with startup validation and automatic default recovery (`50–120 BPM`, `92% SpO2`, `20 s` upload interval).
- Uses a **1-second Timer1 hardware interrupt** (`elapsed_seconds`) to schedule non-blocking HTTP GET uploads to **ThingSpeak** via an **ESP-01 Wi-Fi module** on UART0.
- Provides a hardware-interrupt (**EINT0**) **4×4 keypad menu** to edit thresholds and upload intervals at runtime.

**Out of scope (by design, for this educational prototype):** clinical medical certification, multi-patient wireless mesh networking, battery charging circuitry, and native mobile push notifications.

---

## ✨ Features and Functionality

| Feature | Description |
| :--- | :--- |
| **Vital Signs Acquisition ($\text{I}^2\text{C}0$)** | Reads 18-bit Red and IR FIFO samples at $100\text{ Hz}$ from a MAX30102 pulse oximeter, with automatic `"Place Finger"` detection. |
| **DSP Heart Rate & $\text{SpO}_2$ Calculation** | Computes DC baseline and adaptive valley thresholds on the IR signal for BPM, and applies $\text{SpO}_2 = 104 - 17R$ using the AC/DC ratio-of-ratios. |
| **16×2 Character LCD Feedback** | Shows boot status, saved EEPROM thresholds, Wi-Fi connection progress, live vitals (`HR:xx SpO2:yy%`), alert status, and interactive menus. |
| **Immediate Audible Buzzer Alert** | Drives an active-high piezo buzzer on `P0.20` whenever heart rate or $\text{SpO}_2$ leaves the configured safe band (`ABNORMAL`). |
| **Non-Volatile EEPROM Storage (SPI0)** | Saves $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and the 16-bit upload interval in a 25LC512 64 KB EEPROM with Write-In-Progress (WIP) polling. |
| **Interrupt-Driven Keypad Menu (EINT0)** | Pressing the switch on `P0.16` sets `menu_request` in the ISR and opens the 4×4 keypad configuration menu right after the active 5 s sampling window. |
| **ThingSpeak Cloud Telemetry (UART0)** | Sends `field1` (Heart Rate) and `field2` ($\text{SpO}_2$) over TCP/HTTP (`AT+CIPSTART`, `AT+CIPSEND`) using an ESP-01 module at $9600\text{ baud}$. |
| **Hardware-Timed Upload Scheduler** | Uses a 1-second **Timer1** interrupt tick (`elapsed_seconds`) so cloud upload deadlines remain accurate without blocking delays. |
| **Defensive Firmware Architecture** | Implements $\text{I}^2\text{C}$/SPI timeouts, a bounded null-terminated UART0 RX ring/line buffer, and short, flag-only ISRs. |

---

## 📁 Repository Structure

```text
MAJORPROJECT/
├── README.md                       # Complete project documentation (this file)
├── .gitignore                      # Excludes Keil build outputs (*.o, *.crf, *.axf, *.hex)
└── MAJORPROJECT/                   # Keil µVision firmware source & project files
    ├── MajorProject.uvproj         # Keil µVision project file
    ├── MajorProject.sct            # Linker scatter-load configuration
    ├── Startup.s                   # ARM7 startup, vector table & PLL clock setup
    ├── main_pg.c                   # Boot sequence, super-loop scheduler & upload deadline logic
    ├── MAX.c                       # MAX30102 driver, 5 s FIFO capture, HR/SpO2 DSP & buzzer alert
    ├── menu_pg.c                   # EINT0-triggered 4x4 keypad settings menu & display()
    ├── esp01.c                     # ESP-01 AT-command driver, Wi-Fi join & ThingSpeak HTTP client
    ├── uart0.c                     # UART0 driver (9600 baud) & RX interrupt buffer
    ├── i2c.c                       # I2C0 master driver (100 kHz) with timeout protection
    ├── spi.c                       # SPI0 master driver
    ├── spi_eeprom.c                # 25LC512 EEPROM byte read/write with WIP polling
    ├── lcd.c                       # 16x2 HD44780 8-bit parallel LCD driver
    ├── kpm.c                       # 4x4 matrix keypad scanner, debounce & ReadNum()
    ├── Timer1.c                    # Timer1 1-second hardware tick interrupt
    ├── interrupt_pg.c              # EINT0 external interrupt initialization & ISR
    ├── delay.c                     # Blocking microsecond/millisecond delay routines
    ├── project_pg.h                # Shared structs, global flags & function prototypes
    └── all_defines.h               # Centralized pin map, EEPROM addresses & default thresholds
```

### Key Files at a Glance

| File | Responsibility |
| :--- | :--- |
| `main_pg.c` | Initializes all peripherals, loads EEPROM settings, connects Wi-Fi, and coordinates the continuous monitoring and upload super-loop. |
| `MAX.c` | Configures the MAX30102 sensor, captures 500 Red/IR samples, calculates Heart Rate and $\text{SpO}_2$, and controls the `ABNORMAL` buzzer alert. |
| `menu_pg.c` | Implements the interactive 4×4 keypad menu to view and update $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and upload interval in EEPROM. |
| `esp01.c` | Manages ESP-01 AT handshakes, Wi-Fi association (`AT+CWJAP`), TCP connections, and HTTP GET telemetry uploads to ThingSpeak. |
| `spi_eeprom.c` | Provides reliable byte-level read/write operations for the 25LC512 EEPROM with Write-In-Progress status polling. |
| `Timer1.c` | Generates an accurate 1-second tick (`elapsed_seconds`) for scheduling periodic cloud uploads. |
| `all_defines.h` | Centralizes every LPC2148 GPIO pin assignment, EEPROM memory address, and default limit constant. |

---

## 🧩 System Architecture (Block Diagram)

<div align="center">
  <img width="2200" height="1350" alt="blockdiagram" src="https://github.com/user-attachments/assets/bca3d17d-25e7-4e53-ba80-ce6555554f0f" />
</div>

**Signal & Data Flow:**

- **Inputs** → **MAX30102** optical sensor ($\text{I}^2\text{C}0$, Red + IR PPG samples), **Push-Switch** (external interrupt **EINT0** on `P0.16`), **4×4 Matrix Keypad** (GPIO `P1.16–P1.23`), and saved configuration parameters from the **25LC512 SPI EEPROM** (`SPI0`).
- **Processing (`LPC2148 ARM7TDMI-S`)** → Runs at $\text{CCLK} = 60\text{ MHz}$ ($\text{PCLK} = 15\text{ MHz}$); manages FIFO data acquisition, finger detection, heart-rate valley detection, $\text{SpO}_2$ ratio-of-ratios math, threshold comparisons, menu handling, and AT-command formatting.
- **Outputs** → **16×2 LCD** (8-bit GPIO bus for live vitals, status, and menus), **Piezo Buzzer** (`P0.20` audible alarm when limits are exceeded), and **ESP-01 Wi-Fi Module** (`UART0` at $9600\text{ baud}$ pushing data over HTTP to **ThingSpeak Cloud** for laptop/mobile viewing).

---

## 🔄 Flow Chart

End-to-end execution flow from power-up initialization and EEPROM configuration recall through continuous sensor sampling, local threshold alerting, and periodic ThingSpeak cloud updates:

<div align="center">
  <img width="2000" height="3020" alt="flow chart" src="https://github.com/user-attachments/assets/283be5c4-e0a9-4b04-ad72-76579c54ad1d" />
</div>

**Execution Summary:**

1. **Boot & Peripheral Init:** `Startup.s` locks the PLL ($\text{CCLK} = 60\text{ MHz}$, $\text{PCLK} = 15\text{ MHz}$); firmware initializes $\text{I}^2\text{C}0$, SPI0, 16×2 LCD, 4×4 keypad, UART0 (RX IRQ), EINT0, Timer1, and the MAX30102 sensor.
2. **EEPROM Settings & Wi-Fi Join:** `load_settings()` reads and validates stored thresholds from the 25LC512 EEPROM (`H:50-120 S:92 / Upload:20s`), then `esp01_connectAP()` connects the ESP-01 to the configured Wi-Fi network (`WiFi Ready`).
3. **Menu Interrupt Check:** At the start of each cycle, if `menu_request` was triggered via EINT0, `settings_menu()` lets the user update limits via the keypad and writes them back to EEPROM.
4. **Measurement & Alerting:** Checks finger presence ($\text{mean IR} > 10000$), collects 500 Red/IR samples over ~5 s, computes BPM and $\text{SpO}_2\%$, updates the LCD, and sounds the buzzer if any threshold is crossed (`ABNORMAL`).
5. **Cloud Upload:** When `elapsed_seconds >= next_upload`, `esp01_sendToThingspeak()` transmits `field1` (HR) and `field2` ($\text{SpO}_2$) over HTTP GET and schedules the next upload deadline.

---

## 🔧 Hardware Details

| Component | Quantity | Role in the System | Notes |
| :--- | :--- | :--- | :--- |
| **LPC2148 (ARM7TDMI-S) Development Board** | 1 | Core microcontroller — executes all firmware & DSP logic | Vector India ARM7 board; $F_{\text{OSC}} = 12\text{ MHz}$, $\text{CCLK} = 60\text{ MHz}$, $\text{PCLK} = 15\text{ MHz}$ |
| **MAX30102 Pulse Oximeter Sensor** | 1 | Captures Red and IR photoplethysmography waveforms | $\text{I}^2\text{C}0$ interface at $100\text{ kHz}$, 7-bit address `0x57` |
| **16×2 Character LCD (JHD 162A / HD44780)** | 1 | Displays live BPM, $\text{SpO}_2\%$, status, and configuration menus | 8-bit parallel interface (`P0.8–P0.15`, `P0.18`, `P0.22`, `P0.23`) |
| **4×4 Matrix Keypad** | 1 | Numeric entry and menu navigation for safe limits | Port 1 (`P1.16–P1.19` rows, `P1.20–P1.23` columns) |
| **Push-Button Switch** | 1 | Requests the runtime settings menu via hardware interrupt | Connected to `P0.16` (**EINT0**, falling-edge triggered) |
| **25LC512 (AT25LC512) SPI EEPROM** | 1 | Non-volatile storage ($64\text{ KB}$) for thresholds & upload interval | SPI0 master mode, chip select on `P0.7` |
| **ESP-01 (ESP8266) Wi-Fi Module** | 1 | Connects to $2.4\text{ GHz}$ Wi-Fi and sends HTTP GET updates | UART0 at $9600\text{ baud}$; requires dedicated $3.3\text{ V}$ supply |
| **Piezo Buzzer** | 1 | Local audible alert when HR or $\text{SpO}_2$ is abnormal | Driven active-high via `P0.20` |
| **DB-9 / USB-UART Cable & $5\text{ V}$ Supply** | 1 + 1 | ISP firmware flashing via Flash Magic and regulated board power | Shared on UART0; disconnect ESP-01 TX/RX if ISP sync is blocked |

---

## 🔌 Pin Mapping

Sourced from `all_defines.h`:

| Peripheral | Function | LPC2148 Pin(s) | Notes |
| :--- | :--- | :--- | :--- |
| **ESP-01 Wi-Fi Module** | UART0 TXD0 / RXD0 | `P0.0` / `P0.1` | Cross-wired (TX $\leftrightarrow$ RX), $9600\text{-8-N-1}$ |
| **MAX30102 Sensor** | $\text{I}^2\text{C}0$ SCL0 / SDA0 | `P0.2` / `P0.3` | $100\text{ kHz}$ standard mode (`I2SCLL = I2SCLH = 75`) |
| **25LC512 SPI EEPROM** | SPI0 SCK0 / MISO0 / MOSI0 | `P0.4` / `P0.5` / `P0.6` | Master mode, $\approx 1.07\text{ MHz}$ |
| **25LC512 SPI EEPROM** | Chip Select ($\overline{\text{CS}}$) | `P0.7` | GPIO output, active low |
| **16×2 Character LCD** | Data Bus (D0–D7) | `P0.8` – `P0.15` | 8-bit parallel data lines |
| **Settings Menu Switch** | External Interrupt (EINT0) | `P0.16` | Falling-edge triggered, VIC channel 14 |
| **16×2 Character LCD** | Read/Write (RW) | `P0.18` | Held low (write mode) |
| **Alert Buzzer** | Audible Alarm Output | `P0.20` | GPIO output, active high |
| **16×2 Character LCD** | Control (RS / EN) | `P0.22` / `P0.23` | Register Select & Enable strobe |
| **4×4 Matrix Keypad** | Rows (R0–R3) | `P1.16` – `P1.19` | GPIO outputs |
| **4×4 Matrix Keypad** | Columns (C0–C3) | `P1.20` – `P1.23` | GPIO inputs |

---

## 🛠️ Software Setup & Build Instructions

### Tools Required

- **MCU:** NXP LPC2148 (ARM7TDMI-S)
- **IDE / Compiler:** Keil µVision (ARM MDK) — project files (`MajorProject.uvproj`, `MajorProject.sct`) are included
- **Flash Utility:** Flash Magic (via UART0 / DB-9 serial converter)
- **Language:** Embedded C
- **Cloud & Network:** Free [ThingSpeak](https://thingspeak.com) account and a $2.4\text{ GHz}$ Wi-Fi access point

### Setup & Flashing Steps

1. Clone or download this repository.
2. Create a new channel on **ThingSpeak** with **Field 1** = `Heart Rate` and **Field 2** = `SpO2`, then copy your **Write API Key**.
3. Open `MAJORPROJECT/esp01.c` and replace the credentials at the top of the file:

   ```c
   #define WIFI_SSID             "YOUR_WIFI_SSID"
   #define WIFI_PASSWORD         "YOUR_WIFI_PASSWORD"
   #define THINGSPEAK_WRITE_KEY  "YOUR_THINGSPEAK_WRITE_API_KEY"
   ```

4. Ensure your **ESP-01** module is configured for $9600\text{ baud}$ (`AT+UART_DEF=9600,8,1,0,0`) and powered by a stable $3.3\text{ V}$ regulator with `CH_PD` tied HIGH.
5. Open `MAJORPROJECT/MajorProject.uvproj` in **Keil µVision**, verify *Target Options → Xtal* is **`12.0 MHz`**, and run **Project → Rebuild all target files** to generate `MajorProject.hex`.
6. Put the LPC2148 board into **ISP mode**, select `LPC2148` and `12 MHz` in **Flash Magic**, and flash `MajorProject.hex`.
7. Switch the board back to **Run mode** and press **Reset**.

### EEPROM Memory Map & Factory Defaults (`25LC512`)

| Address | Parameter | Default | Valid Range |
| :--- | :--- | :--- | :--- |
| `0x0000` | Heart Rate Minimum ($\text{HR}_{\min}$) | `50` BPM | $30 - 200\text{ BPM}$ |
| `0x0001` | Heart Rate Maximum ($\text{HR}_{\max}$) | `120` BPM | $> \text{HR}_{\min}$ and $\le 220\text{ BPM}$ |
| `0x0002` | $\text{SpO}_2$ Minimum ($\text{SpO}_{2,\min}$) | `92` % | $70 - 100\%$ |
| `0x0003` – `0x0004` | Cloud Upload Interval (LSB / MSB) | `20` s | $15 - 3600\text{ s}$ |

---

## ⌨️ Keypad Configuration Menu — Usage Guide

1. Press the **Settings Switch** (`P0.16`, **EINT0**) at any time during monitoring. The ISR sets `menu_request`, and the menu opens as soon as the current 5-second measurement window completes.
2. Select an option on the 4×4 keypad (`1.HR  2.SpO2 / 3.Time  D.Exit`):
   - **`1`** → **HR Limits:** Enter `HR Min` ($30\text{–}200$) and `HR Max` ($> \text{HR Min}$ up to $220$). Saved to EEPROM `0x0000–0x0001`.
   - **`2`** → **$\text{SpO}_2$ Limit:** Enter `SpO2 Min` ($70\text{–}100\%$). Saved to EEPROM `0x0002`.
   - **`3`** → **Upload Time:** Enter `Upload sec` ($15\text{–}3600\text{ s}$). Saved to EEPROM `0x0003–0x0004`.
   - **`D`** → **Exit:** Displays the active saved thresholds on the LCD (`H:50-120 S:92 / Upload:20s`), resets the upload timer, and resumes monitoring.
3. **Data Entry Controls:**
   - Keys **`0`–`9`** enter digits (echoed on LCD line 2).
   - Key **`*`** acts as backspace.
   - Key **`=`** confirms the entered number (out-of-range inputs show `Invalid Value` and prompt again).

---

## 🧪 Testing Instructions

### Test Setup

1. Flash the compiled firmware onto the LPC2148 board and verify the 16×2 LCD displays `PulseGuard / Starting...`.
2. Confirm the saved limits appear (`H:50-120 S:92 / Upload:20s`), followed by `ESP AT Test` $\rightarrow$ `Connecting WiFi` $\rightarrow$ `WiFi Ready`.
3. Open your ThingSpeak channel dashboard in a browser to monitor incoming data points.

### Test Case Matrix

| \# | Test Case | Steps | Expected Result |
| :--- | :--- | :--- | :--- |
| 1 | Boot & EEPROM load | Power on the board | LCD shows `PulseGuard / Starting...` followed by saved limits from 25LC512 EEPROM |
| 2 | Wi-Fi initialization | Observe boot network sequence | LCD progresses `ESP AT Test` $\rightarrow$ `Connecting WiFi` $\rightarrow$ `WiFi Ready` |
| 3 | No-finger standby | Leave the MAX30102 uncovered | LCD displays `Place Finger`; buzzer remains OFF; no upload occurs |
| 4 | Normal reading | Rest fingertip gently on MAX30102 for ~5 s | LCD displays `HR:xx SpO2:yy%` and `Normal`; buzzer remains OFF |
| 5 | Abnormal HR / $\text{SpO}_2$ alert | Trigger a reading outside saved limits (or lower limits via menu) | LCD line 2 displays `ABNORMAL` and the piezo buzzer sounds immediately |
| 6 | Cloud telemetry upload | Maintain a valid reading until upload timer expires | LCD displays `Cloud Uploading` $\rightarrow$ `DATA SENT` / `Upload OK`; points plot on ThingSpeak Field 1 & Field 2 |
| 7 | Runtime limit update | Press EINT0 switch $\rightarrow$ `1` $\rightarrow$ enter new HR limits $\rightarrow$ `D` | New limits display on LCD, take effect immediately, and persist across a power cycle |
| 8 | Invalid input rejection | Enter `10` for Upload Time ($< 15\text{ s}$) or $\text{HR}_{\max} < \text{HR}_{\min}$ | LCD displays `Invalid Value` / `15..3600 sec` and retains previous EEPROM values |

---

## 🩹 Troubleshooting Guidelines

| Symptom | Likely Root Cause | Resolution |
| :--- | :--- | :--- |
| `ESP Not Found` | No reply to `AT` command | Check TX/RX crossover (`P0.0` $\leftrightarrow$ RX, `P0.1` $\leftrightarrow$ TX), stable $3.3\text{ V}$ power rail, `CH_PD` HIGH, and $9600\text{ baud}$ setting |
| `WiFi Error` | AP association failed ($> 20\text{ s}$) | Confirm the router is $2.4\text{ GHz}$ (ESP-01 does not support $5\text{ GHz}$), check SSID/password in `esp01.c`, and check signal strength |
| `TCP Error` / `Send Error` | Socket connection or HTTP GET failed | Ensure internet connectivity on the Wi-Fi network (avoid captive portals) and add a bulk capacitor on the ESP-01 $3.3\text{ V}$ supply |
| `Check Channel` | HTTP request sent without `200 OK` | Verify the ThingSpeak Write API Key in `esp01.c` and keep upload interval $\ge 15\text{ s}$ (ThingSpeak free-tier rate limit) |
| `MAX30102 Not Found` | Sensor not answering at $\text{I}^2\text{C}$ `0x57` | Verify `P0.2` (SCL) and `P0.3` (SDA) connections, pull-up resistors, and $3.3\text{ V}$ sensor power |
| Stuck on `Place Finger` | Mean IR reading $\le 10000$ | Cover the sensor optical window completely with your fingertip and shield from strong ambient light |
| `Reading Unstable` | Finger movement or excessive pressure | Hold your finger steady with light, uniform pressure for the full 5-second sampling window |
| Menu opens after a few seconds | Cooperative super-loop design | EINT0 sets a flag immediately and opens the menu right after the current 5-second FIFO window finishes |
| Flash Magic fails to connect | UART0 shared with ESP-01 | Disconnect ESP-01 TX/RX jumper wires while programming the LPC2148 via ISP |

---

## 🌍 Real-Time Use Cases

1. **Home Health Supervision** — Allows family members to monitor elderly or recovering patients' heart rate and oxygen saturation remotely via ThingSpeak.
2. **Hostel & Clinic Triage** — Provides quick vitals screening with immediate audible alerts when readings fall outside safe thresholds.
3. **Fitness & Recovery Tracking** — Monitors resting heart rate and $\text{SpO}_2$ recovery trends over configurable logging intervals.
4. **Remote / Rural Health Posts** — Operates as a standalone embedded node without requiring a local PC or complex hospital infrastructure.
5. **Embedded Systems Capstone Demonstration** — Integrates $\text{I}^2\text{C}$, SPI, UART, hardware timers, external interrupts, EEPROM persistence, and cloud HTTP APIs on an ARM7 microcontroller.

---

## 📸 Application Screenshots / Output Results

### 13.1 Step-by-Step Hardware Execution Output

The composite below shows the live 16×2 LCD states on the ARM7 development board from system boot and EEPROM limit recall through Wi-Fi connection, finger detection, abnormal threshold alerting, and ThingSpeak cloud confirmation:

> **[PASTE YOUR STEP-BY-STEP OUTPUT COLLAGE IMAGE (`Code_Generated_Image.jpeg.jpg`) HERE IN GITHUB EDIT MODE — select this line and press Ctrl+V]**

#### 🗺️ Visual Validation Reference

| Stage in Composite | LCD Display / System State |
| :--- | :--- |
| **1. Boot Splash** | `PulseGuard / Starting...` — PLL clock lock & peripheral initialization |
| **2. EEPROM Recall** | `H:50-120 S:92 / Upload:20s` — Active safe limits loaded from 25LC512 EEPROM |
| **3. ESP-01 Handshake** | `ESP AT Test` — UART0 AT command communication verified |
| **4. Wi-Fi Association** | `Connecting WiFi` $\rightarrow$ `WiFi Ready` — Connected to $2.4\text{ GHz}$ access point |
| **5. Standby Prompt** | `Place Finger` — Waiting for fingertip placement on MAX30102 |
| **6. Abnormal Alert** | `HR:49 SPO2:87% / ABNORMAL` — Limit violation detected; piezo buzzer activated |
| **7. Cloud Upload** | `Uploading....` $\rightarrow$ `DATA SENT` — Telemetry transmitted to ThingSpeak via HTTP GET |

### 13.2 Hardware Prototype Setup Photo

Full assembled LPC2148 ARM7 development board wired with the MAX30102 optical sensor, ESP-01 Wi-Fi module, 25LC512 EEPROM, 4×4 matrix keypad, and 16×2 LCD during live operation:

> **[<img width="1512" height="2214" alt="Code_Generated_Image jpeg" src="https://github.com/user-attachments/assets/000b7d16-46a4-4614-8c38-6e76ef5300e5" />
]**

### 13.3 ThingSpeak Cloud Output Graphs

Live **Field 1 (`Heart Rate`)** and **Field 2 (`SpO2`)** time-series charts logged on ThingSpeak from the PulseGuard hardware node:

<div align="center">
  <img width="720" height="1560" alt="WhatsApp Image 2026-12-01 at 14 11 13" src="https://github.com/user-attachments/assets/cce67b68-f107-4b8f-b6ba-9e7691e55b95" />
</div>

---

## ✅ Project Submission Checklist

- [x] Project implemented and tested on LPC2148 ARM7 hardware with MAX30102, 25LC512 EEPROM, 16×2 LCD, 4×4 keypad, buzzer, and ESP-01.
- [x] Repository includes all Embedded C source/header files and Keil µVision project files (`MajorProject.uvproj`, `MajorProject.sct`).
- [x] System Architecture Block Diagram and Monitoring Workflow Flow Chart included in documentation.
- [x] Step-by-step hardware execution photos, board setup photo, and ThingSpeak cloud output charts documented.
- [ ] Real Wi-Fi SSID/password and ThingSpeak Write API Key removed or replaced with placeholders before pushing to a public repository.
- [ ] GitHub repository link submitted through the student portal and ready for hardware demonstration & viva.

---

## 👤 Author

- **Student Name:** Shaik Peeran Babu
- **Programme:** Embedded Systems — Vector India, Hyderabad
- **Microcontroller Platform:** NXP LPC2148 (ARM7TDMI-S)

---

## 📄 License

This project is developed as an educational embedded-systems prototype. It is **not** a certified medical device and must not be used for clinical diagnosis or medical treatment.
