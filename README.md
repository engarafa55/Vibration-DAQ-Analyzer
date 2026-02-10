# 🏠 Vibration DAQ — High-Speed Vibration Data Acquisition System

<p align="center">
<img src="https://img.shields.io/badge/Status-Active-brightgreen?style=for-the-badge" alt="Status">
<img src="https://img.shields.io/badge/Developed-June_2024-blueviolet?style=for-the-badge" alt="Developed">
<img src="https://img.shields.io/badge/Platform-Arduino-blue?style=for-the-badge" alt="Platform">
<img src="https://img.shields.io/badge/Language-C%2B%2B-orange?style=for-the-badge" alt="Language">
<img src="https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge" alt="License">
</p>

A focused, **Arduino-based high-speed vibration data acquisition (DAQ) system** for capturing free-vibration decay curves and extracting damping parameters in real-time. The firmware is optimized for monitoring a single-axis accelerometer (MPU6050) and computing logarithmic decrement and damping ratio on-board.

---

## 📑 Table of Contents

- [📖 Project Overview](#-project-overview)
- [🏗 System Architecture](#-system-architecture)
- [🧩 Hardware Components](#-hardware-components)
- [📂 Folder Structure](#-folder-structure)
- [📁 Source Files Documentation](#-source-files-documentation)
  - [Vibration_DAQ.ino](#vibration_daqino)
- [🔄 System Workflow Diagram](#-system-workflow-diagram)
- [⚡ How to Build & Run](#-how-to-build--run)
- [✨ Features](#-features)
- [🔌 Pin Mapping](#-pin-mapping)
- [🛠 Technical Documentation](#-technical-documentation)
- [🚀 Future Improvements](#-future-improvements)
- [📄 License](#-license)
- [👤 Author](#-author)

---

## 📖 Project Overview

**Vibration DAQ** is designed to capture **Free Vibration Decay** curves with an MPU6050 accelerometer connected to an Arduino. The firmware focuses on accurate timing, simple on-board signal conditioning, and automated parameter extraction (Logarithmic Decrement method) so that damping can be quantified immediately without offline post-processing.

Development Period: June 2024

> **ℹ️ Context:** Originally implemented as a lab project for a **Mechanical Vibrations course at college (2024).** The code reads MPU6050 acceleration, applies a moving-average filter, and runs an on-board peak detection/analysis routine when triggered.

**Key Capabilities:**

* Real-time 100 Hz sampling and streaming for plotting.
* On-board simple moving-average filter for smoothing.
* Automatic analysis mode that extracts peak amplitudes, period, logarithmic decrement, and damping ratio.
* Serial textual report output suitable for saving or manual logging.

---

## 🏗 System Architecture

The software is structured to keep sampling deterministic while allowing a blocking analysis routine to run when a vibration event is detected.

### **Software Layers**

1. **Application / Sketch (`Vibration_DAQ.ino`):** Initializes sensor and serial, runs main sampling loop, triggers analysis.
2. **Drivers (Adafruit MPU6050):** Handles sensor initialization and event reads.
3. **Signal Conditioning:** Moving Average Filter (SMA) implemented in firmware to smooth raw accelerometer readings.
4. **Analysis Module (`analyzeVibration()`):** Blocking routine for peak detection, timing, and parameter extraction using micros().

### **Core Logic Flow**

- **Monitoring Mode:** Samples at 100 Hz, streams filtered acceleration to Serial Plotter for observation.
- **Trigger Condition:** When filtered acceleration exceeds **1.0 m/s²**, the system enters **Analysis Mode**.
- **Analysis Mode:** The analyzer finds two consecutive peaks (first and second cycle), measures time between them, computes logarithmic decrement and damping ratio, prints a report, then returns to Monitoring Mode.

---

## 🧩 Hardware Components

| Component                    | Quantity | Description                                 |
| :--------------------------- | :------: | :------------------------------------------ |
| **Arduino (Uno/Mega)** |    1    | Main microcontroller board.                 |
| **MPU6050**            |    1    | 3-axis accelerometer/gyro (I2C).            |
| **USB Cable**          |    1    | Serial connection to PC for data & reports. |

---

## 📂 Folder Structure

```text
VibrationDAQ/
├── Vibration_DAQ.ino   # Main Arduino Sketch (Setup, Loop, Analysis)
└── README.md           # This documentation file
```
---

## 📁 Source Files Documentation
### 📄 Vibration_DAQ.ino
**Description:**
High-speed vibration DAQ firmware. Initializes the MPU6050, calibrates offsets, samples acceleration at 100 Hz, filters data using a Simple Moving Average (SMA), streams values for plotting, and triggers a blocking analysis routine when a vibration threshold is exceeded.

**Code Blocks Overview:**

*   **Header & Configuration (Lines 1–60):** Includes necessary libraries (Adafruit_MPU6050, Wire), defines the sampling rate (100 Hz), filter window size (5 samples), and calibration global variables.
    **Example:**
    ```cpp
    #include <Adafruit_MPU6050.h>
    // DAQ Configuration - 100Hz Sampling Rate
    const unsigned long SAMPLING_INTERVAL_MICROS = 10000;

    // Filter Configuration
    const int FILTER_WINDOW_SIZE = 5;
    float readings[FILTER_WINDOW_SIZE];
    ```

*   **Setup Routine (Lines 62–91):** Initializes Serial communication (115200 baud), configures MPU6050 settings (±2G Range, 94Hz Bandwidth), and executes the initial sensor calibration sequence.
    **Example:**
    ```cpp
    void setup(void) {
      Serial.begin(115200);
      mpu.begin();
      
      mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
      mpu.setFilterBandwidth(MPU6050_BAND_94_HZ);
      
      // Perform Calibration (Zero-ing)
      calibrateSensor(200);
    }
    ```

*   **Main Loop (Lines 97–122):** Implements the non-blocking 100 Hz sampling logic using `micros()`. It reads sensor data, applies the Moving Average Filter, checks the vibration threshold (>1.0 m/s²), and either plots data or triggers the analysis routine.
    **Example:**
    ```cpp
    void loop() {
      unsigned long currentTime = micros();
      // Non-blocking sampling at 100Hz
      if (currentTime - previousTime >= SAMPLING_INTERVAL_MICROS) {
        previousTime = currentTime;
        
        // Trigger Analysis if signal > 1.0 m/s^2
        if (smoothData > 1.0) analyzeVibration();
      }
    }
    ```

*   **Helper Functions (Lines 124–End):** Contains the core logic for `calibrateSensor` (Zero-ing offset), `applyMovingAverageFilter` (Smoothing noise), and `analyzeVibration` (Peak detection & Physics calculation).
    **Example:**
    ```cpp
    void analyzeVibration() {
      // Blocking analysis routine
      while (!peak1Found) {
          // Find First Peak logic...
      }
      
      float logDec = log(peak1 / peak2);
      float damping = logDec / (2 * PI);
    }
    ```

---

## 🔄 System Workflow Diagram

```mermaid
graph TD
    Start["System Start"] --> Init["Init I2C & Serial & Calibrate"]
    Init --> Monitor["Monitoring Mode (100 Hz Sampling)"]
    Monitor --> Check{"Accel > 1.0 m/s^2?"}
    Check -- No --> Plot["Stream filtered values to Serial Plotter"]
    Plot --> Monitor
    Check -- Yes --> Analyze["Enter Analysis Mode (blocking)"]
    Analyze --> Peak1["Detect Peak 1 (global max)"]
    Peak1 --> ZeroCross["Wait for zero crossing & positive cycle"]
    ZeroCross --> Peak2["Detect Peak 2 (next max)"]
    Peak2 --> Compute["Compute T_d, δ (log dec), ζ (damping)"]
    Compute --> Report["Print Report to Serial Monitor"]
    Report --> Debounce["Delay 2s"]
    Debounce --> Monitor
```

---

## ⚡ How to Build & Run

**Prerequisites**
*   Arduino IDE (v1.8.x or v2.x)
*   **Libraries:**
    *   `Adafruit_MPU6050`
    *   `Adafruit_Sensor`
    *   `Wire` (built-in)

**Installation Steps**

1. **Clone/Download** the repository.
2. **Open** `Vibration_DAQ.ino` in the Arduino IDE.
3. **Install Libraries:** Go to `Sketch -> Include Library -> Manage Libraries...` and search/install `Adafruit_MPU6050` and `Adafruit_Sensor`.
4. **Connect Hardware:** Wire MPU6050 to I2C pins (SDA/SCL) on your board.
5. **Select Board & Port:** `Tools -> Board -> (Your Arduino)`, `Tools -> Port -> (Serial port).`.
6. **Upload:** Click Upload (➡️).
7. **Serial Monitor / Plotter:**
    *   Open **Serial Plotter** to visualize the waveform.
    *   Open **Serial Monitor** (115200 baud) to view analysis reports.

---

## ✨ Features

### 📡 Automated Data Analysis Algorithm
To eliminate human error in manual graph reading, the firmware implements an on-board Peak Detection Algorithm. The system operates in a hybrid mode:

*   **Monitoring Mode:** The system samples data at 100 Hz and applies a Moving Average Filter to stream clean waveforms to the Serial Plotter.
*   **Analysis Mode (Triggered):** When acceleration exceeds a threshold of $1.0\ m/s^2$, the system pauses plotting and executes the following sequence:

1.  **Peak Acquisition:** The algorithm tracks the signal to identify the global maximum of the first cycle ($x_1$) and the second cycle ($x_2$) by monitoring slope changes and zero-crossing points.
2.  **Time Measurement:** Precision timers (`micros()`) record the exact timestamp of each peak to calculate the Period ($T_d$).
3.  **Parameter Extraction:** The microcontroller computes the Logarithmic Decrement ($\delta$) and Damping Ratio ($\zeta$) in real-time using the derived peak amplitudes:

$$ \zeta = \frac{1}{2\pi} \ln \left( \frac{x_1}{x_2} \right) $$

**Outcome:** This feature allows for immediate quantification of the damping performance without post-processing external CSV files.

### 3. Output Format (What to Expect)
When you open the Serial Monitor (not the Plotter), set the baud rate to 115200, and shake the sensor, you will see a report generated as follows:

```Plaintext
--- Vibration Detected! Analyzing... ---
Peak 1: 8.42 m/s^2
Peak 2: 5.12 m/s^2
Period (dt): 0.2000 s
Log Dec (delta): 0.4976
Damping Ratio (zeta): 0.0792
Damped Freq (fd): 5.00 Hz
----------------------------------------
```

---

## 🔌 Pin Mapping

This project communicates with the MPU6050 over I2C. Verify SDA/SCL pins for your board:

| Module                  | Pin       | Type   | Function                       |
| :---------------------- | :-------- | :----- | :----------------------------- |
| **MPU6050 (I2C)** | SDA / SCL | I2C    | Accelerometer + Gyro           |
| **USB**           | USB Port  | Serial | PC Communication (115200 baud) |

---

## 🛠 Technical Documentation

**Key Functions**

*   `calibrateSensor(int samples)`: Averages samples accelerometer readings while the sensor is stationary to compute and store `offsetX` (bias). Called during `setup()`.
*   `applyMovingAverageFilter(float newReading)`: Implements an SMA with a circular buffer of size `FILTER_WINDOW_SIZE`. Used to smooth the raw X-axis acceleration prior to threshold detection or plotting.
*   `analyzeVibration()`: Blocking analysis routine executed when `smoothData > 1.0`. Sequence:
    1.  Find first peak (global max before first zero-crossing).
    2.  Wait for the next positive cycle.
    3.  Find second peak.
    4.  Compute dt, logDec, damping (approximate zeta), and fd.
    5.  Print a structured textual report to Serial Monitor.

**Notes & Assumptions**

*   Sampling interval uses `micros()` with `SAMPLING_INTERVAL_MICROS = 10000` (100 Hz).
*   The damping ratio is approximated as $\zeta \approx \dfrac{1}{2\pi}\ln\left(\dfrac{x_1}{x_2}\right)$ for lightly damped systems.
*   The analyzer is blocking (~1–2 seconds) and includes a 2-second debounce delay after reporting.

---

## 🚀 Future Improvements

*   Non-blocking analysis (use circular buffer + FSM) to avoid long delays during analysis.
*   CSV logging to SD or streaming CSV over Serial for offline analysis.
*   Peak-finding improvements (interpolation for sub-sample accuracy).
*   Support for multi-axis analysis (X, Y, Z) and automated gravity compensation on Z.

---

## 📄 License

This project is open-source and available under the MIT License.

---

## 👤 Author

✍️ **Abdelrahman Arafa**

*   Role: Mechatronics Engineer & Embedded Systems Developer
*   Project: Vibration DAQ — High-Speed Vibration Data Acquisition System
*   Email: [engarafa55@gmail.com](mailto:engarafa55@gmail.com)

---