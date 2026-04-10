#include <Wire.h>
#include <SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h>

NAU7802 nau;
TwoWire I2CBUS = TwoWire(0);

// I2C pins for Heltec WiFi LoRa 32 V3
static const int I2C_SDA = 41;
static const int I2C_SCL = 42;

// Settings
static const int NUM_SAMPLES_OFFSET = 50;
static const int NUM_SAMPLES_MEASURE = 20;
static const unsigned long PRINT_INTERVAL_MS = 500;

long offsetCounts = 0;
unsigned long lastPrint = 0;

// ---------- Helper functions ----------

bool waitForAvailable(unsigned long timeoutMs = 1000) {
  unsigned long start = millis();
  while (!nau.available()) {
    if (millis() - start > timeoutMs) return false;
    delay(1);
  }
  return true;
}

long readAverageCounts(int samples) {
  long long sum = 0;

  for (int i = 0; i < samples; i++) {
    if (!waitForAvailable()) {
      Serial.println("ERROR: NAU7802 timeout while waiting for data.");
      return 0;
    }
    sum += nau.getReading();
  }

  return (long)(sum / samples);
}

void tareSystem() {
  Serial.println();
  Serial.println("Taring... keep the setup at the zero reference position.");
  delay(2000);

  offsetCounts = readAverageCounts(NUM_SAMPLES_OFFSET);

  Serial.print("New offsetCounts = ");
  Serial.println(offsetCounts);
  Serial.println("Tare complete.");
  Serial.println();
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  t  -> tare / set zero position");
  Serial.println("  r  -> read one averaged sample");
  Serial.println("  h  -> show help");
  Serial.println("  or type a displacement value in mm, e.g. 0.5 or 1.0");
  Serial.println();
  Serial.println("Suggested workflow:");
  Serial.println("1) Move setup to zero position");
  Serial.println("2) Send: t");
  Serial.println("3) Move support by known displacement");
  Serial.println("4) Type the displacement in mm, e.g. 1.0");
  Serial.println("5) Copy mm + corrected counts into Excel");
  Serial.println();
}

void printMeasurementLine(float displacementMm) {
  long rawCounts = readAverageCounts(NUM_SAMPLES_MEASURE);
  long correctedCounts = rawCounts - offsetCounts;

  Serial.print("DATA, mm=");
  Serial.print(displacementMm, 3);
  Serial.print(", rawCounts=");
  Serial.print(rawCounts);
  Serial.print(", correctedCounts=");
  Serial.println(correctedCounts);
}

void printLiveValues() {
  long rawCounts = readAverageCounts(NUM_SAMPLES_MEASURE);
  long correctedCounts = rawCounts - offsetCounts;

  Serial.print("LIVE, rawCounts=");
  Serial.print(rawCounts);
  Serial.print(", correctedCounts=");
  Serial.println(correctedCounts);
}

// ---------- Setup ----------

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("=== NAU7802 Displacement Calibration ===");

  I2CBUS.begin(I2C_SDA, I2C_SCL);

  if (!nau.begin(I2CBUS)) {
    Serial.println("ERROR: NAU7802 not found. Check wiring.");
    while (1) delay(1000);
  }

  // Typical settings
  nau.setGain(NAU7802_GAIN_128);
  nau.setSampleRate(NAU7802_SPS_40);

  if (!nau.calibrateAFE()) {
    Serial.println("ERROR: NAU7802 AFE calibration failed.");
    while (1) delay(1000);
  }

  Serial.println("NAU7802 initialised successfully.");
  printHelp();

  tareSystem();
}

// ---------- Main loop ----------

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() > 0) {
      if (input.equalsIgnoreCase("t")) {
        tareSystem();
      }
      else if (input.equalsIgnoreCase("r")) {
        printLiveValues();
      }
      else if (input.equalsIgnoreCase("h")) {
        printHelp();
      }
      else {
        // Try to interpret input as displacement in mm
        float displacementMm = input.toFloat();

        // toFloat returns 0.0 also for invalid input, so distinguish "0" from invalid strings
        bool validNumber = false;
        if (input == "0" || input == "0.0" || input == "0.00" || input == "0.000") {
          validNumber = true;
        } else {
          validNumber = (displacementMm != 0.0f);
        }

        if (validNumber) {
          printMeasurementLine(displacementMm);
        } else {
          Serial.println("Unknown command. Type h for help.");
        }
      }
    }
  }

  if (millis() - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = millis();
    printLiveValues();
  }
}