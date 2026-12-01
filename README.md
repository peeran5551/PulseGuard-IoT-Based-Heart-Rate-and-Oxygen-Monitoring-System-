<div align="center">

# PulseGuard

### IoT-Based Heart Rate and Oxygen ($\text{SpO}_2$) Monitoring System

*An ARM7 (LPC2148) embedded system that continuously measures heart rate and blood-oxygen saturation, displays live readings on a 16×2 LCD, triggers a local buzzer alert when values cross safe thresholds, and logs telemetry to the ThingSpeak cloud.*

![MCU](https://img.shields.io/badge/MCU-LPC2148%20ARM7TDMI--S-0b6efd)
![Language](https://img.shields.io/badge/language-Embedded%20C-555555)
![IDE](https://img.shields.io/badge/IDE-Keil%20%C2%B5Vision-orange)
![Sensor](https://img.shields.io/badge/sensor-MAX30102-d6336c)
![IoT](https://img.shields.io/badge/cloud-ThingSpeak-2e8b57)
![Status](https://img.shields.io/badge/status-tested%20on%20hardware-brightgreen)

</div>

---

## Table of Contents

1. [Overview](#1-overview)
2. [Key Features](#2-key-features)
3. [System Architecture & Block Diagram](#3-system-architecture--block-diagram)
4. [Hardware Specifications](#4-hardware-specifications)
5. [Firmware Architecture](#5-firmware-architecture)
6. [Project Workflow](#6-project-workflow)
7. [Getting Started](#7-getting-started)
8. [Using the Device](#8-using-the-device)
9. [Output & Hardware Results](#9-output--hardware-results)
10. [Troubleshooting](#10-troubleshooting)
11. [Known Limitations & Future Work](#11-known-limitations--future-work)
12. [Repository Structure](#12-repository-structure)
13. [Disclaimer](#13-disclaimer)
14. [Acknowledgements & Author](#14-acknowledgements--author)

---

## 1. Overview

**Aim.** Design and build an IoT-based health-monitoring prototype that continuously measures a person's **heart rate (BPM)** and **blood-oxygen saturation ($\text{SpO}_2$)**, displays them locally, and publishes them to an IoT cloud platform for remote monitoring. When a reading crosses predefined safe limits, the system triggers an **audible and visual alert** (LCD status + buzzer) to enable timely attention.

**How it works.** A **MAX30102** optical pulse-oximeter sensor connected via $\text{I}^2\text{C}0$ streams Red and Infrared (IR) photoplethysmography samples at $100\text{ Hz}$. The **LPC2148** firmware collects a 5-second sample window ($500\text{ samples}$), verifies finger placement, and computes heart rate (via valley detection on the IR waveform) and $\text{SpO}_2$ (via the Red/IR ratio-of-ratios method). Results are rendered on a **16×2 HD44780 LCD** and checked against threshold limits stored in a **25LC512 SPI EEPROM** so user configurations survive power cycles. At a configurable interval driven by **Timer1**, an **ESP-01** Wi-Fi module pushes the readings to **ThingSpeak** over HTTP. Pressing a push-switch wired to **EINT0** opens a 4×4 matrix keypad menu to update safe limits and upload intervals at runtime.

---

## 2. Key Features

| | Feature |
|---|---|
| ❤️ | **Vital Signs Acquisition:** Measures Heart Rate ($\text{BPM}$) and $\text{SpO}_2$ ($\%$) from a MAX30102 sensor over $\text{I}^2\text{C}0$, including automatic `"Place Finger"` detection. |
| 🖥️ | **Local Display:** Real-time readings (`HR:xx SpO2:yy%`) and health status (`Normal` / `ABNORMAL`) on a 16×2 JHD 162A (HD44780) character LCD. |
| 🔔 | **Threshold Alerting:** Activates an audible buzzer alarm whenever $\text{HR} < \text{HR}_{\min}$, $\text{HR} > \text{HR}_{\max}$, or $\text{SpO}_2 < \text{SpO}_{2,\min}$. |
| 💾 | **Non-Volatile Settings:** Safe-limit thresholds and cloud upload intervals are stored in a **25LC512 64 KB SPI EEPROM** with boot-time validation and automatic default recovery. |
| ⌨️ | **Runtime Keypad Menu:** External interrupt (**EINT0**) switch triggers an interactive 4×4 keypad configuration menu to adjust HR limits, $\text{SpO}_2$ limit, and upload interval. |
| ☁️ | **Cloud Telemetry:** Connects to Wi-Fi via an **ESP-01 (ESP8266)** over UART0 AT commands and logs data to **ThingSpeak** (`field1 = Heart Rate`, `field2 = SpO2`). |
| ⏱️ | **Hardware-Timed Scheduling:** Uses a 1-second **Timer1** interrupt tick (`elapsed_seconds`) for accurate, non-blocking upload scheduling. |
| 🛡️ | **Defensive Embedded Design:** Includes $\text{I}^2\text{C}$/SPI timeouts, bounded UART0 RX buffer handling, lightweight ISRs, and EEPROM Write-In-Progress (WIP) polling. |

---

## 3. System Architecture & Block Diagram

<div align="center">
  <img width="1264" height="900" alt="blockdiagram" src="blockdiagram.jpeg" />
</div>

### Architecture Breakdown

* **Core Controller (`LPC2148 ARM7TDMI-S`):** Powered by a $5\text{ V}$ regulated supply (stepped down on-board to $3.3\text{ V}$), running at $\text{CCLK} = 60\text{ MHz}$ and $\text{PCLK} = 15\text{ MHz}$. Manages sensor acquisition, signal processing, threshold comparisons, UI rendering, and cloud communication.
* **Measurement & Connectivity (Green Path):**
  * **MAX30102 Optical Sensor:** Communicates bi-directionally over $\text{I}^2\text{C}0$ (`P0.2` SCL, `P0.3` SDA) to deliver Red and IR FIFO samples.
  * **ESP-01 Wi-Fi Module:** Interfaces over **UART0** (`P0.0` TX, `P0.1` RX) at $9600\text{ baud}$ using AT commands to send HTTP GET updates over Wi-Fi.
* **User Configuration (Orange Path):**
  * **4×4 Matrix Keypad + Push-Switch:** The push-switch triggers external interrupt **EINT0** (`P0.16`), while the 4×4 keypad scans rows/columns via **GPIO** (`P1.16–P1.23`) for numeric limit entry.
* **Display, Storage & Cloud (Blue Path):**
  * **16×2 LCD:** Driven in 8-bit parallel mode via **GPIO** (`P0.8–P0.15`, `P0.18`, `P0.22`, `P0.23`) for live vitals, Wi-Fi status, and configuration menus.
  * **25LC512 EEPROM:** Connected via **SPI0** (`P0.4–P0.6`, CS on `P0.7`) to retain user-configured thresholds across power loss.
  * **ThingSpeak Cloud & Remote Dashboard:** Receives time-stamped telemetry and visualizes historical charts accessible on any laptop or mobile browser.
* **Safety Alert (Red Path):**
  * **Buzzer:** Driven by **GPIO** (`P0.20`) to sound an immediate local alarm when measured vitals fall outside safe thresholds.

---

## 4. Hardware Specifications

### 4.1 Bill of Materials

| Component | Description / Role | Interface |
|---|---|---|
| **LPC2148 Development Board** | Vector India *Advanced Development Board for ARM7* ($12\text{ MHz}$ crystal, PLL $\times 5 \rightarrow 60\text{ MHz}$) | Core MCU |
| **MAX30102 Module** | Integrated pulse-oximetry and heart-rate sensor (Red + IR LEDs) | $\text{I}^2\text{C}0$ (Addr: `0x57`) |
| **16×2 LCD (JHD 162A)** | HD44780-compatible alphanumeric display | GPIO (8-bit parallel) |
| **4×4 Matrix Keypad** | On-board 16-key tactile matrix for threshold input | GPIO (4×4 scan) |
| **Push-Switch** | Tactile switch to request the settings menu | EINT0 |
| **25LC512 (AT25LC512)** | $64\text{ KB}$ ($512\text{ Kbit}$) serial EEPROM for persistent settings | SPI0 |
| **ESP-01 (ESP8266)** | Wi-Fi transceiver module for TCP/HTTP cloud uploads | UART0 ($9600\text{ bps}$) |
| **Piezo Buzzer** | Audible indicator for abnormal vitals | GPIO |
| **Power & Programmer** | $5\text{ V}$ regulated DC adapter + DB-9 / USB-UART cable for Flash Magic ISP | UART0 |

### 4.2 Pin Mapping (`all_defines.h`)

| Peripheral / Signal | LPC2148 Pin(s) | Configuration & Notes |
|---|---|---|
| **UART0 TXD0 / RXD0** | `P0.0` / `P0.1` | Wired to ESP-01 (cross TX $\leftrightarrow$ RX), $9600\text{-8-N-1}$ |
| $\text{I}^2\text{C}0$ **SCL0 / SDA0** | `P0.2` / `P0.3` | MAX30102 @ $100\text{ kHz}$ (`I2SCLL = I2SCLH = 75`) |
| **SPI0 SCK0 / MISO0 / MOSI0** | `P0.4` / `P0.5` / `P0.6` | Master mode, $\approx 1.07\text{ MHz}$ |
| **EEPROM Chip Select ($\overline{\text{CS}}$)** | `P0.7` | GPIO output (active low) |
| **LCD Data Bus (D0–D7)** | `P0.8` – `P0.15` | 8-bit data interface |
| **Menu Request Switch (EINT0)** | `P0.16` | Falling-edge triggered external interrupt (VIC ch 14) |
| **LCD Read/Write (RW)** | `P0.18` | Held low (write mode) |
| **Alert Buzzer** | `P0.20` | GPIO output (active high) |
| **LCD Control (RS / EN)** | `P0.22` / `P0.23` | Register Select & Enable strobe |
| **Keypad Rows (R1–R4)** | `P1.16` – `P1.19` | GPIO outputs |
| **Keypad Columns (C1–C4)** | `P1.20` – `P1.23` | GPIO inputs |

### 4.3 Clock & Timer Configuration

| Parameter | Setting | Resulting Frequency / Period |
|---|---|---|
| **External Crystal ($F_{\text{OSC}}$)** | $12\text{ MHz}$ | Base oscillator |
| **System Clock ($\text{CCLK}$)** | PLL Multiplier $\times 5$ (`PLLCFG = 0x24`) | $60\text{ MHz}$ |
| **Peripheral Clock ($\text{PCLK}$)** | `VPBDIV = 0` ($\text{CCLK} / 4$) | $15\text{ MHz}$ |
| **UART0 Baud Generator** | Divisor $= 98$ | $\approx 9566\text{ bps}$ ($-0.4\%$ error vs. $9600\text{ bps}$) |
| **Timer1 Tick** | Prescaler $= 14999$, `MR0 = 1000` | $1\text{ ms}$ tick $\rightarrow 1\text{ s}$ interrupt |

---

## 5. Firmware Architecture

```text
┌────────────────────────────────────────────────────────────────────────────────┐
│  APPLICATION LAYER                                                             │
│    main_pg.c     Boot sequence, super-loop scheduler, upload deadline check    │
│    MAX.c         5 s FIFO acquisition, HR / SpO2 DSP math, alert & buzzer      │
│    menu_pg.c     EINT0-triggered keypad menu, validation, display()            │
├────────────────────────────────────────────────────────────────────────────────┤
│  SERVICE LAYER                                                                 │
│    esp01.c       AT-command parser, Wi-Fi join, ThingSpeak HTTP GET client     │
│    spi_eeprom.c  25LC512 byte read/write with Write-In-Progress (WIP) polling  │
├────────────────────────────────────────────────────────────────────────────────┤
│  HARDWARE ABSTRACTION / DRIVERS                                                │
│    i2c.c  spi.c  uart0.c  lcd.c  kpm.c  Timer1.c  interrupt_pg.c  delay.c      │
├────────────────────────────────────────────────────────────────────────────────┤
│  CONFIGURATION & HEADERS                                                       │
│    project_pg.h (types, shared flags, prototypes)   all_defines.h (pins/limits)│
├────────────────────────────────────────────────────────────────────────────────┤
│  HARDWARE PERIPHERALS (LPC2148)                                                │
│    I2C0, SPI0, UART0, Timer1, EINT0, GPIO, Vectored Interrupt Controller (VIC) │
└────────────────────────────────────────────────────────────────────────────────┘
```

### 5.1 Interrupt Service Routines (ISRs)

| Interrupt Source | VIC Channel | Behavior |
|---|---|---|
| **UART0 RX** | Channel 6 | Appends incoming ESP-01 response bytes into a bounded, null-terminated buffer (safely drops excess bytes on overflow). |
| **EINT0** | Channel 14 | Sets the `menu_request` flag and clears the interrupt flag; UI execution is deferred cleanly to the main loop. |
| **Timer1 MR0** | Channel 5 | Increments the global `elapsed_seconds` counter every $1\text{ second}$. |

### 5.2 EEPROM Memory Map (`25LC512`)

| Byte Address | Parameter | Factory Default | Allowed Range |
|---|---|---|---|
| `0x0000` | Heart Rate Minimum ($\text{HR}_{\min}$) | `50` BPM | $30 - 200\text{ BPM}$ |
| `0x0001` | Heart Rate Maximum ($\text{HR}_{\max}$) | `120` BPM | $> \text{HR}_{\min}$ and $\le 220\text{ BPM}$ |
| `0x0002` | $\text{SpO}_2$ Minimum ($\text{SpO}_{2,\min}$) | `92` % | $70 - 100\%$ |
| `0x0003` – `0x0004` | Cloud Upload Interval (16-bit LSB/MSB) | `20` s | $15 - 3600\text{ s}$ |

On startup, `load_settings()` reads and validates these 5 bytes. If the EEPROM is blank (`0xFF`) or out of range, factory defaults are loaded into RAM and written back to EEPROM.

---

## 6. Project Workflow

<div align="center">
  <img width="900" alt="flow chart" src="flow%20chart.jpeg" />
</div>

### 6.1 Step-by-Step Execution Flow

1. **Power-On & Peripheral Initialization:**
   * `Startup.s` configures the PLL ($\text{CCLK} = 60\text{ MHz}$, $\text{PCLK} = 15\text{ MHz}$) and initializes the buzzer pin (`P0.20`) LOW.
   * Drivers for $\text{I}^2\text{C}0$, **SPI0, 16×2 LCD, 4×4 Keypad, UART0 (RX IRQ), EINT0, Timer1 (1 s tick),** and the **MAX30102** sensor are initialized.
2. **EEPROM Configuration Load:**
   * Reads stored $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and upload interval from the **25LC512 EEPROM** and briefly displays the active limits on the LCD (`H:50-120 S:92 / Upload:20s`).
3. **Wi-Fi Connection:**
   * Initializes the **ESP-01** module (`AT`, `ATE0`, `AT+CIPMUX=0`) and joins the configured Wi-Fi Access Point (`AT+CWJAP`), displaying `WiFi Ready` upon success.
4. **Continuous Monitoring Loop (`while(1)`):**
   * **Settings Check:** Checks if the **EINT0** push-switch set `menu_request`. If requested, opens the keypad configuration menu to update and save new thresholds/intervals to EEPROM.
   * **Finger Detection:** Prompts `"Place Finger"` if mean IR intensity is below threshold ($\le 10000$).
   * **Data Acquisition ($5\text{ s}$ window):** Reads $500$ Red and IR sample pairs at $100\text{ Hz}$ ($10\text{ ms}$ intervals) from the MAX30102 FIFO (`reg 0x07`).
   * **Signal Processing:**
     * *Heart Rate:* Computes DC baseline and adaptive threshold on the IR buffer, detects pulse valleys, and calculates $\text{BPM} = 6000 / \text{avg\_interval}$.
     * *$\text{SpO}_2$:* Computes the AC/DC ratio-of-ratios $R = \frac{\text{AC}_{\text{red}} / \text{DC}_{\text{red}}}{\text{AC}_{\text{ir}} / \text{DC}_{\text{ir}}}$ and applies $\text{SpO}_2 = 104 - 17R$.
   * **Local Display & Safety Alert:** Updates the LCD with `HR:xx SpO2:yy%`. Compares readings against EEPROM limits; triggers `"ABNORMAL"` + buzzer if any limit is violated, otherwise shows `"Normal"`.
   * **Cloud Telemetry:** When `elapsed_seconds >= next_upload`, transmits `field1` (HR) and `field2` ($\text{SpO}_2$) to ThingSpeak via ESP-01 HTTP GET and schedules the next deadline.

### 6.2 Keypad Configuration Menu

Pressing the **EINT0 switch** queues a menu request, which opens immediately after the active 5-second sampling window finishes:

* **`[1]` HR Limits:** Enter `HR Min` ($30\text{–}200$) followed by `HR Max` ($> \text{HR Min}$ up to $220$) $\rightarrow$ saved to `0x0000–0x0001`.
* **`[2]` $\text{SpO}_2$ Limit:** Enter `SpO2 Min` ($70\text{–}100\%$) $\rightarrow$ saved to `0x0002`.
* **`[3]` Upload Time:** Enter `Upload sec` ($15\text{–}3600\text{ s}$) $\rightarrow$ saved to `0x0003–0x0004`.
* **`[D]` Exit:** Displays updated settings on the LCD, resets the upload timer, and resumes monitoring.
* **Input Controls:** Keys `0–9` enter digits, `*` acts as backspace, and `=` confirms the entry.

---

## 7. Getting Started

### 7.1 Prerequisites

* **Keil µVision (ARM MDK)** to compile `MAJORPROJECT/MajorProject.uvproj`
* **Flash Magic** (or compatible LPC21xx ISP utility) + DB-9 / USB-UART converter
* A **ThingSpeak** account with a channel configured for **Field 1** (`Heart Rate`) and **Field 2** (`SpO2`)
* A $2.4\text{ GHz}$ **Wi-Fi network** (ESP-01 does not support $5\text{ GHz}$ bands)

### 7.2 Configure Wi-Fi & ThingSpeak Credentials

Open `MAJORPROJECT/esp01.c` and update the network and API macros before building:

```c
#define WIFI_SSID             "YOUR_WIFI_SSID"
#define WIFI_PASSWORD         "YOUR_WIFI_PASSWORD"
#define THINGSPEAK_WRITE_KEY  "YOUR_THINGSPEAK_WRITE_API_KEY"
```

> ⚠️ **Security Note:** Never commit real Wi-Fi passwords or API keys to version control. Compiled `.hex` and `.axf` binaries also embed these strings in plain text, so ensure build artifacts remain ignored in `.gitignore`.

### 7.3 ESP-01 Baud Rate Setup

The LPC2148 UART0 driver communicates at $9600\text{ baud}$. If your ESP-01 defaults to $115200\text{ baud}$, configure it once via a USB-TTL serial terminal:

```text
AT+UART_DEF=9600,8,1,0,0
```

Ensure the ESP-01 has a clean **$3.3\text{ V}$ supply** capable of handling $\sim 300\text{ mA}$ transmit bursts and that `CH_PD` (`EN`) is pulled HIGH.

### 7.4 Build & Flash

1. Open `MAJORPROJECT/MajorProject.uvproj` in **Keil µVision**.
2. Verify *Target Options* $\rightarrow$ *Xtal* is set to **`12.0 MHz`** and *Create HEX File* is enabled.
3. Click **Project** $\rightarrow$ **Rebuild all target files** to generate `MajorProject.hex`.
4. Place the LPC2148 board into **ISP mode** (hold ISP switch, press Reset), select `LPC2148` and `12 MHz` in **Flash Magic**, and flash `MajorProject.hex` over UART0.
5. Switch back to **Run mode** and press **Reset** (disconnect ESP-01 TX/RX during flashing if ISP auto-sync is obstructed).

---

## 8. Using the Device

1. **Boot & Self-Check:** Power on the board. The LCD displays `"PulseGuard / Starting..."`, followed by the loaded EEPROM thresholds (`H:50-120 S:92 / Upload:20s`).
2. **Network Handshake:** Observe `"ESP AT Test"` $\rightarrow$ `"Connecting WiFi"` $\rightarrow$ `"WiFi Ready"`.
3. **Taking a Reading:** When `"Place Finger"` appears, rest your fingertip gently and steadily over the MAX30102 optical window. After ~5 seconds, the LCD updates with your BPM and $\text{SpO}_2\%$.
4. **Monitoring Alerts:** If your heart rate or oxygen saturation exits the configured safe band, the second LCD line changes to `"ABNORMAL"` and the buzzer sounds until a normal reading is recorded or the finger is removed.
5. **Cloud Sync:** At each scheduled interval, the LCD briefly shows `"Uploading...."` followed by `"DATA SENT"` / `"Upload OK"`.

---

## 9. Output & Hardware Results

### 9.1 Step-by-Step Hardware Execution Output

<div align="center">
  <img width="900" alt="Step-by-step LCD execution output" src="Code_Generated_Image.jpeg.png" />
</div>

**Observed Step-by-Step Stages (shown above):**

1. **System Boot (`PulseGuard / Starting...`):** Confirms PLL clock lock, peripheral initialization, and 16×2 LCD startup.
2. **EEPROM Threshold Recall (`H:50-120 S:92 / Upload:20s`):** Loads saved $\text{HR}_{\min}$, $\text{HR}_{\max}$, $\text{SpO}_{2,\min}$, and upload interval from the `25LC512` EEPROM.
3. **ESP-01 Handshake & Wi-Fi Join (`ESP AT Test` $\rightarrow$ `Connecting WiFi` $\rightarrow$ `WiFi Ready`):** Verifies UART0 AT communication and associates with the configured Wi-Fi access point.
4. **Finger Placement Prompt (`Place Finger`):** Sensor enters standby until a fingertip is placed over the MAX30102 optical window.
5. **Threshold Alert Verification (`HR:49 SPO2:87% / ABNORMAL`):** Demonstrates real-time violation detection ($\text{HR} < 50\text{ BPM}$ and $\text{SpO}_2 < 92\%$), triggering the LCD alert banner and active piezo buzzer.
6. **Cloud Telemetry Confirmation (`Uploading....` $\rightarrow$ `DATA SENT`):** Confirms successful TCP connection and HTTP `200 OK` upload to ThingSpeak.

### 9.2 ThingSpeak Cloud Visualization

<div align="center">
  <img width="650" alt="ThingSpeak Field 1 Heart Rate and Field 2 SpO2 Charts" src="WhatsApp%20Image%202026-12-01%20at%2014.11.13.jpeg" />
</div>

* **Field 1 Chart (`Heart Rate`):** Plots continuous $\text{BPM}$ readings transmitted from the LPC2148 node over time.
* **Field 2 Chart (`SpO2`):** Plots blood-oxygen saturation ($\%$) trends alongside timestamps for remote health supervision.

---

## 10. Troubleshooting

| LCD / System Symptom | Probable Cause | Recommended Fix |
|---|---|---|
| `ESP Not Found` | No response to `AT` command | Verify TX/RX crossover (`P0.0` $\leftrightarrow$ RX, `P0.1` $\leftrightarrow$ TX), $3.3\text{ V}$ power rail, `CH_PD` HIGH, and $9600\text{ baud}$ setting. |
| `WiFi Error` | AP association timed out ($> 20\text{ s}$) | Confirm $2.4\text{ GHz}$ Wi-Fi band, check SSID/password spelling in `esp01.c`, and ensure adequate signal strength. |
| `TCP Error` / `Send Error` | Socket connection or HTTP GET failed | Check internet access on the router (avoid captive portals) and verify bulk capacitors on the ESP-01 $3.3\text{ V}$ rail. |
| `Check Channel` | HTTP request sent without `200 OK` | Verify the ThingSpeak Write API Key and ensure the upload interval is $\ge 15\text{ s}$ (ThingSpeak free-tier rate limit). |
| `MAX30102 Not Found` | $\text{I}^2\text{C}$ NACK at address `0x57` | Check `P0.2` (SCL) and `P0.3` (SDA) wiring, pull-up resistors, and $3.3\text{ V}$ sensor supply. |
| Stuck on `Place Finger` | Mean IR value $\le 10000$ | Cover the sensor window completely with the fingertip and shield from strong direct ambient light. |
| `Reading Unstable` | Motion artifacts or variable pressure | Hold your finger still with light, consistent pressure for the entire 5-second sampling window. |
| Menu responds after delay | Intentional cooperative scheduling | The EINT0 flag is serviced immediately upon completion of the active 5-second FIFO sampling cycle. |

---

## 11. Known Limitations & Future Work

### Current Limitations

* **Educational Prototype Only:** The $\text{SpO}_2$ calculation ($\text{SpO}_2 = 104 - 17R$) uses an uncalibrated linear approximation and is not clinically validated against a medical-grade pulse oximeter.
* **Heart-Rate Upper Bound:** Valley detection enforces a minimum peak-to-peak spacing of $65\text{ samples}$ ($0.65\text{ s}$ at $100\text{ Hz}$), capping accurate detection around $\sim 92\text{ BPM}$. Reducing this refractory window in `MAX.c` to $\sim 35\text{ samples}$ extends measurement up to $\sim 170\text{ BPM}$.
* **Software Sample Pacing:** FIFO reads are paced via `delay_ms(10)` plus $\text{I}^2\text{C}$ transaction overhead, slightly lowering the effective sampling frequency below $100\text{ Hz}$.
* **Blocking 5-Second Window:** Keypad menu requests and cloud uploads execute between 5-second sampling blocks.

### Planned Enhancements

* **Hardware FIFO / Timer Pacing:** Drive MAX30102 sampling via timer interrupts or FIFO `A_FULL` interrupts for exact $100\text{ Hz}$ timing.
* **Automated Cloud Alerts:** Configure ThingSpeak *React* + ThingHTTP/MQTT webhooks to trigger instant SMS, email, or mobile push notifications on abnormal vitals.
* **On-Chip RTC Integration:** Utilize the LPC2148 internal Real-Time Clock (`rtc.c`) to attach local timestamps to readings.
* **Signal Filtering:** Add a digital DC-removal and band-pass filter to improve motion-artifact immunity.

---

## 12. Repository Structure

```text
MAJORPROJECT/
├── README.md
├── .gitignore                                       # Ignores Keil build artifacts (*.o, *.crf, *.axf, *.hex)
├── blockdiagram.jpeg                                # System architecture block diagram
├── flow chart.jpeg                                  # Monitoring workflow flowchart
├── Code_Generated_Image.jpeg.png                    # Combined step-by-step LCD output collage
├── WhatsApp Image 2026-12-01 at 14.11.13.jpeg       # ThingSpeak Field 1 & Field 2 chart screenshot
└── MAJORPROJECT/
    ├── MajorProject.uvproj                          # Keil µVision project file
    ├── MajorProject.sct                             # Linker scatter file
    ├── Startup.s                                    # ARM7 startup & PLL clock configuration
    ├── main_pg.c                                    # Boot sequence, super-loop, upload scheduler
    ├── MAX.c                                        # MAX30102 driver, HR / SpO2 calculation, buzzer alert
    ├── menu_pg.c                                    # EINT0 keypad configuration menu & display()
    ├── esp01.c                                      # ESP-01 AT-command driver & ThingSpeak HTTP upload
    ├── uart0.c                                      # UART0 initialization & RX interrupt buffer
    ├── i2c.c                                        # I2C0 master driver
    ├── spi.c                                        # SPI0 master driver
    ├── spi_eeprom.c                                 # 25LC512 EEPROM byte read/write driver
    ├── lcd.c                                        # 16x2 HD44780 8-bit LCD driver
    ├── kpm.c                                        # 4x4 matrix keypad scanner & ReadNum()
    ├── Timer1.c                                     # 1-second hardware timer tick
    ├── interrupt_pg.c                               # EINT0 interrupt setup & ISR
    ├── delay.c                                      # Blocking millisecond/microsecond delays
    ├── project_pg.h                                 # Shared globals, structs & function prototypes
    └── all_defines.h                                # Pin definitions, EEPROM addresses & default limits
```

---

## 13. Disclaimer

**PulseGuard** is developed strictly as an **academic and educational embedded-systems prototype**. It is **not** a certified medical device and must not be used for clinical diagnosis, treatment, or medical decision-making. Optical fingertip measurements are sensitive to movement, ambient light, skin pigmentation, and contact pressure.

---

## 14. Acknowledgements & Author

* **Project Guidance & Lab Hardware:** Vector India Embedded Systems Programme (*Advanced Development Board for ARM7*).
* **Datasheets & Cloud Platform:** Analog Devices / Maxim Integrated (MAX30102), Microchip (25LC512), Espressif (ESP8266 / ESP-01), NXP (LPC2148), and MathWorks (ThingSpeak).

**Author:** Shaik Peeran Babu

**License:** MIT License (add a `LICENSE` file before publishing)
