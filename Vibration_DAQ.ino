/**
 * @file Vibration_DAQ.ino
 * @brief High-Speed Vibration Data Acquisition System (DAQ)
 *
 * Ideally suited for capturing "Free Vibration Decay" curves to analyze
 * structural damping properties (Logarithmic Decrement method).
 *
 * Features:
 * - High Baud Rate (115200) for real-time plotting.
 * - Sensor Calibration (Zero-ing) at startup.
 * - Simple Moving Average Filter (SMA) for signal smoothing.
 * - Non-blocking loop for consistent sampling rate.
 *
 * @author Abdelrahman Arafa
 * @date June 2024
 */

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

/* =========================================================================
 *                               CONSTANTS & CONFIG
 * ========================================================================= */

// --- DAQ Configuration ---
const unsigned long SAMPLING_INTERVAL_MICROS =
    10000; // 10ms = 100Hz Sampling Rate
// Nyquist Theorem: 100Hz sampling is good for signals up to ~40Hz (Structural
// resonance)

// --- Filter Configuration ---
const int FILTER_WINDOW_SIZE = 5;   // Size of Moving Average Window
float readings[FILTER_WINDOW_SIZE]; // Circular buffer
int readIndex = 0;
float total = 0;
float average = 0;

// --- Calibration Variables ---
float offsetX = 0;
float offsetY = 0;
float offsetZ = 0;
bool isCalibrated = false;

/* =========================================================================
 *                               GLOBAL OBJECTS
 * ========================================================================= */

Adafruit_MPU6050 mpu;

/* =========================================================================
 *                               FUNCTION PROTOTYPES
 * ========================================================================= */

void calibrateSensor(int samples);
float applyMovingAverageFilter(float newReading);
void analyzeVibration();

/* =========================================================================
 *                               MAIN SETUP
 * ========================================================================= */

void setup(void) {
  // 1. High-Speed Serial Communication
  Serial.begin(115200);
  while (!Serial)
    delay(10);

  Serial.println(F("Initializing Vibration DAQ System..."));

  // 2. Initialize MPU6050
  if (!mpu.begin()) {
    Serial.println(F("Failed to find MPU6050 chip"));
    while (1) {
      delay(10);
    }
  }

  // 3. Configure Sensor for Vibration Analysis
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G); // Most structures vibrate < 2G
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_94_HZ); // Enable hardware LPF

  // 4. Perform Calibration (Zero-ing) - Sensor must be stationary!
  Serial.println(F("Calibrating... Keep sensor STILL."));
  calibrateSensor(200); // Take 200 samples to find offset
  Serial.println(F("Calibration Complete. Starting DAQ..."));

  // Initialize Filter Buffer
  for (int i = 0; i < FILTER_WINDOW_SIZE; i++)
    readings[i] = 0;
}

/* =========================================================================
 *                               MAIN LOOP
 * ========================================================================= */

void loop() {
  static unsigned long previousTime = 0;
  unsigned long currentTime = micros();

  // Non-blocking sampling at 100Hz
  if (currentTime - previousTime >= SAMPLING_INTERVAL_MICROS) {
    previousTime = currentTime;

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // --- Signal Conditioning ---
    // 1. Raw Read & Zero Offset Removal (Focus on X-Axis for 1D vibration)
    float rawData = a.acceleration.x - offsetX;

    // 2. Digital Filtering (Moving Average)
    float smoothData = applyMovingAverageFilter(rawData);

    // --- Real-time Logic ---
    // Trigger Analysis if signal exceeds 1.0 m/s^2 (start of vibration)
    if (smoothData > 1.0) {
      analyzeVibration();
    } else {
      // Otherwise, keep plotting for visual check
      Serial.println(smoothData);
    }
  }
}

/* =========================================================================
 *                            HELPER FUNCTIONS
 * ========================================================================= */

/**
 * @brief Calibrates the accelerometer by averaging 'samples' readings
 *        and storing the bias as an offset.
 */
void calibrateSensor(int samples) {
  float sumX = 0;
  sensors_event_t a, g, temp;

  for (int i = 0; i < samples; i++) {
    mpu.getEvent(&a, &g, &temp);
    sumX += a.acceleration.x;
    delay(5); // Small delay to allow new sample
  }

  offsetX = sumX / samples;

  // Optionally calibrate Y/Z if needed
  // offsetY = sumY / samples;
  // offsetZ = sumZ / samples;
  // Note: Z-axis includes gravity (9.81), so offsetZ usually subtracts gravity
  // too
}

/**
 * @brief Implements a Simple Moving Average (SMA) Filter
 *
 * @param newReading New sensor value
 * @return float Averaged value
 */
float applyMovingAverageFilter(float newReading) {
  // Subtract the last reading
  total = total - readings[readIndex];

  // Add new reading
  readings[readIndex] = newReading;
  total = total + readings[readIndex];

  // Advance to next position in the array
  readIndex = readIndex + 1;

  // Wrap around to the beginning
  if (readIndex >= FILTER_WINDOW_SIZE) {
    readIndex = 0;
  }

  // Calculate average
  average = total / FILTER_WINDOW_SIZE;
  return average;
}

/**
 * @brief  Captures the decay curve and calculates Damping properties
 *         Blocking function: Takes control for approx 1-2 seconds
 */
void analyzeVibration() {
  Serial.println(F("\n--- Vibration Detected! Analyzing... ---"));

  float peak1 = 0;
  float peak2 = 0;
  unsigned long t1 = 0;
  unsigned long t2 = 0;

  // Maintain consistent sampling timing locally
  unsigned long localPrevTime = micros();

  // -----------------------------------------------------
  // Phase 1: Find First Peak (Global Max until Zero Crossing)
  // -----------------------------------------------------
  bool peak1Found = false;
  while (!peak1Found) {
    unsigned long current = micros();
    if (current - localPrevTime >= SAMPLING_INTERVAL_MICROS) {
      localPrevTime = current;

      // Read & Filter (Must duplicate read logic to maintain filter state)
      sensors_event_t a, g, temp;
      mpu.getEvent(&a, &g, &temp);
      float val = applyMovingAverageFilter(a.acceleration.x - offsetX);

      // Track Max
      if (val > peak1) {
        peak1 = val;
        t1 = current;
      }

      // Zero Crossing (Falling Edge) - signal goes negative
      if (val < 0) {
        peak1Found = true;
      }

      // Timeout safety (2 seconds)
      if (current - t1 > 2000000 && t1 != 0)
        break;
    }
  }

  // -----------------------------------------------------
  // Phase 2: Wait for Next Positive Cycle (Valley & Rise)
  // -----------------------------------------------------
  bool positiveCrossing = false;
  while (!positiveCrossing) {
    unsigned long current = micros();
    if (current - localPrevTime >= SAMPLING_INTERVAL_MICROS) {
      localPrevTime = current;

      sensors_event_t a, g, temp;
      mpu.getEvent(&a, &g, &temp);
      float val = applyMovingAverageFilter(a.acceleration.x - offsetX);

      if (val > 0)
        positiveCrossing = true;
    }
  }

  // -----------------------------------------------------
  // Phase 3: Find Second Peak
  // -----------------------------------------------------
  bool peak2Found = false;
  while (!peak2Found) {
    unsigned long current = micros();
    if (current - localPrevTime >= SAMPLING_INTERVAL_MICROS) {
      localPrevTime = current;

      sensors_event_t a, g, temp;
      mpu.getEvent(&a, &g, &temp);
      float val = applyMovingAverageFilter(a.acceleration.x - offsetX);

      if (val > peak2) {
        peak2 = val;
        t2 = current;
      }

      if (val < 0)
        peak2Found = true;
    }
  }

  // -----------------------------------------------------
  // Phase 4: Compute & Report
  // -----------------------------------------------------
  if (peak1 > 0 && peak2 > 0) {
    float dt = (t2 - t1) / 1000000.0; // Seconds
    float logDec = log(peak1 / peak2);
    float damping = logDec / (2 * PI); // Approx for small damping
    float fd = 1.0 / dt;

    Serial.print(F("Peak 1: "));
    Serial.print(peak1);
    Serial.println(F(" m/s^2"));
    Serial.print(F("Peak 2: "));
    Serial.print(peak2);
    Serial.println(F(" m/s^2"));
    Serial.print(F("Period (dt): "));
    Serial.print(dt, 4);
    Serial.println(F(" s"));
    Serial.print(F("Log Dec (delta): "));
    Serial.println(logDec, 4);
    Serial.print(F("Damping Ratio (zeta): "));
    Serial.println(damping, 4);
    Serial.print(F("Damped Freq (fd): "));
    Serial.print(fd, 2);
    Serial.println(F(" Hz"));
  } else {
    Serial.println(F("Error: Could not detect valid peaks."));
  }
  Serial.println(F("----------------------------------------\n"));

  // Debounce to avoid immediate re-trigger on residue
  delay(2000);

  // Reset filter buffer to avoid 'delay' artifacts affecting next read?
  // No, actually we want to keep continuity, but the delay(2000) breaks
  // real-time continuity anyway. It's fine for a blocking analyzer.
}
