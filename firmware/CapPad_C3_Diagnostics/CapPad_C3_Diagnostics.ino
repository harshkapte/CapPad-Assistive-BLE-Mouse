/*
  CapPad / CAP1206 register and electrode diagnostics
  ESP32-C3 SuperMini: SDA GPIO3, SCL GPIO2, ALERT# GPIO4.
  Sensor address: 0x28. USB serial: 115200 baud.

  Runs without the Bluetooth mouse library. Use this sketch for
  six-channel signed deltas, I2C bring-up and calibration checks.

  Serial: p plot | d detail | i registers | a CS4/5 recalibrate
          A all recalibrate | c clear INT | s scan I2C
          t statistics | z reset stats | r reset I2C | h help
*/

#include <Arduino.h>
#include <Wire.h>
#include <stdlib.h>

const uint8_t PIN_SDA = 3;
const uint8_t PIN_SCL = 2;
const uint8_t PIN_ALERT = 4;
const uint8_t CAP1206_ADDR = 0x28;
const uint8_t CHANNEL_COUNT = 6;
const int SOFTWARE_THRESHOLD = 20;
const uint32_t SAMPLE_PERIOD_MS = 100;

bool sensorFound = false;
bool plotMode = true;  // start with live signed readings
uint32_t lastSampleTime = 0;
uint32_t lastProbeTime = 0;
uint32_t goodFrames = 0;
uint32_t badFrames = 0;
uint32_t noiseFrames = 0;
uint32_t failedCalibrationFrames = 0;
uint8_t consecutiveFailures = 0;
int minDelta[CHANNEL_COUNT];
int maxDelta[CHANNEL_COUNT];
uint32_t positiveCount[CHANNEL_COUNT] = {0};
uint32_t negativeCount[CHANNEL_COUNT] = {0};
uint32_t touchCount[CHANNEL_COUNT] = {0};
volatile uint32_t alertEdges = 0;

void IRAM_ATTR onAlertFalling() {
  alertEdges++;
}

void startI2C() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(50000);
  Wire.setTimeOut(100);
}

bool readRegister(uint8_t reg, uint8_t &result) {
  for (uint8_t retry = 0; retry < 3; ++retry) {
    Wire.beginTransmission(CAP1206_ADDR);
    Wire.write(reg);
    // Keep the STOP-then-read sequence used during board bring-up.
    if (Wire.endTransmission(true) == 0) {
      if (Wire.requestFrom((uint8_t)CAP1206_ADDR, (uint8_t)1) == 1 && Wire.available()) {
        result = Wire.read();
        return true;
      }
    }
    delay(2);
  }
  return false;
}

bool writeRegister(uint8_t reg, uint8_t value) {
  for (uint8_t retry = 0; retry < 3; ++retry) {
    Wire.beginTransmission(CAP1206_ADDR);
    Wire.write(reg);
    Wire.write(value);
    if (Wire.endTransmission(true) == 0) return true;
    delay(2);
  }
  return false;
}

bool detectCAP1206(bool verbose) {
  uint8_t id = 0;
  bool good = readRegister(0xFD, id) && id == 0x67;
  if (verbose) {
    if (good) Serial.println("CAP1206 FOUND: Product ID 0x67");
    else Serial.println("CAP1206 NOT FOUND: check power, GND, SDA GPIO3, SCL GPIO2");
  }
  return good;
}

void showReg(uint8_t reg, const char *name) {
  uint8_t value;
  if (readRegister(reg, value)) {
    Serial.printf("%-26s [0x%02X] = 0x%02X (%u)\n", name, reg, value, value);
  } else {
    Serial.printf("%-26s [0x%02X] = READ FAILED\n", name, reg);
  }
}

void showFullDiagnostics() {
  Serial.println("\n========== CAP1206 / ESP32-C3 DIAGNOSTICS ==========");
  sensorFound = detectCAP1206(true);
  if (!sensorFound) return;

  showReg(0xFD, "Product ID");
  showReg(0xFE, "Manufacturer ID");
  showReg(0xFF, "Revision");
  showReg(0x00, "Main Control");
  showReg(0x02, "General Status");
  showReg(0x03, "Touch Status");
  showReg(0x0A, "Noise Flags");
  showReg(0x1F, "Sensitivity");
  showReg(0x20, "Configuration");
  showReg(0x21, "Enabled Channels");
  showReg(0x24, "Averaging / Sampling");
  showReg(0x26, "Calibration Status");
  showReg(0x27, "Interrupt Enable");
  showReg(0x2E, "Base Count Out of Limit");

  uint8_t enabled = 0, general = 0, calibration = 0, noise = 0, baseOut = 0;
  bool ok = readRegister(0x21, enabled) &&
            readRegister(0x02, general) &&
            readRegister(0x26, calibration) &&
            readRegister(0x0A, noise) &&
            readRegister(0x2E, baseOut);
  if (ok) {
    Serial.printf("\nACAL_FAIL(bit5):%s  BC_OUT(bit6):%s\n",
                  (general & 0x20) ? "YES" : "NO",
                  (general & 0x40) ? "YES" : "NO");
    Serial.println("NOTE: 0x26 channel bits indicate a failure only if ACAL_FAIL is set.");
  }

  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    uint8_t base = 0, cal = 0, threshold = 0;
    bool got = readRegister(0x50 + i, base) &&
               readRegister(0xB1 + i, cal) &&
               readRegister(0x30 + i, threshold);
    if (!got) {
      Serial.printf("CS%u: register read FAILED\n", (unsigned)(i + 1));
      continue;
    }
    Serial.printf("CS%u: Enabled=%s Base=%u CalMSB=%u TouchThreshold=%u",
                  (unsigned)(i + 1),
                  !ok ? "?" : ((enabled & (1 << i)) ? "YES" : "NO"),
                  base, cal, threshold);
    if (ok) {
      Serial.printf(" Noise=%u BaseOut=%u CalFail=%u",
                    (unsigned)((noise >> i) & 1),
                    (unsigned)((baseOut >> i) & 1),
                    (unsigned)(((general & 0x20) ? calibration : 0) >> i & 1));
    }
    Serial.println();
  }
  Serial.printf("ALERT GPIO4: %s; falling edges: %lu\n",
                digitalRead(PIN_ALERT) ? "HIGH" : "LOW",
                (unsigned long)alertEdges);
  Serial.println("===================================================\n");
}

void resetStats() {
  goodFrames = badFrames = noiseFrames = failedCalibrationFrames = 0;
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    minDelta[i] = 127;
    maxDelta[i] = -128;
    positiveCount[i] = negativeCount[i] = touchCount[i] = 0;
  }
}

void showStats() {
  Serial.printf("\nValid:%lu Failed:%lu Noise:%lu CalFail:%lu ALERT-falling:%lu\n",
                (unsigned long)goodFrames,
                (unsigned long)badFrames,
                (unsigned long)noiseFrames,
                (unsigned long)failedCalibrationFrames,
                (unsigned long)alertEdges);
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    if (goodFrames == 0) {
      Serial.printf("CS%u: no frames yet\n", (unsigned)(i + 1));
    } else {
      Serial.printf("CS%u MIN:%+4d MAX:%+4d POS(>=20):%lu NEG(<=-20):%lu TOUCH:%lu\n",
                    (unsigned)(i + 1), minDelta[i], maxDelta[i],
                    (unsigned long)positiveCount[i],
                    (unsigned long)negativeCount[i],
                    (unsigned long)touchCount[i]);
    }
  }
  Serial.println();
}

void updateStats(const int d[CHANNEL_COUNT], uint8_t touch, uint8_t noise,
                 uint8_t general) {
  goodFrames++;
  if (noise & 0x3F) noiseFrames++;
  if (general & 0x20) failedCalibrationFrames++;
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    if (d[i] < minDelta[i]) minDelta[i] = d[i];
    if (d[i] > maxDelta[i]) maxDelta[i] = d[i];
    if (d[i] >= SOFTWARE_THRESHOLD) positiveCount[i]++;
    if (d[i] <= -SOFTWARE_THRESHOLD) negativeCount[i]++;
    if (touch & (1 << i)) touchCount[i]++;
  }
}

bool clearInterrupt() {
  uint8_t mainCtrl = 0;
  return readRegister(0x00, mainCtrl) &&
         writeRegister(0x00, mainCtrl & (uint8_t)~0x01);
}

bool readFrame(int delta[CHANNEL_COUNT], uint8_t &touch,
               uint8_t &noise, uint8_t &general, uint8_t &cal,
               uint8_t &interruptBefore) {
  uint8_t ctrl = 0;
  if (!readRegister(0x00, ctrl) ||
      !readRegister(0x02, general) ||
      !readRegister(0x26, cal) ||
      !readRegister(0x03, touch) ||
      !readRegister(0x0A, noise)) return false;
  interruptBefore = ctrl & 0x01;

  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    uint8_t raw;
    if (!readRegister(0x10 + i, raw)) return false;
    delta[i] = (int8_t)raw; // SIGNED: works for -128..+127
  }
  // Acknowledge INT to allow ALERT# to deassert after processing.
  return writeRegister(0x00, ctrl & (uint8_t)~0x01);
}

void showPlot(const int delta[CHANNEL_COUNT]) {
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    Serial.print("CS");
    Serial.print(i + 1);
    Serial.print(':');
    Serial.print(delta[i]);
    Serial.print('\t');
  }
  Serial.println("Zero:0\tPositiveLimit:20\tNegativeLimit:-20");
}

void showDetail(const int delta[CHANNEL_COUNT], uint8_t touch,
                uint8_t noise, uint8_t general, uint8_t cal,
                uint8_t interruptBefore) {
  int strongest = -1;
  int peakMagnitude = SOFTWARE_THRESHOLD - 1;
  Serial.print("DELTA:");
  for (uint8_t i = 0; i < CHANNEL_COUNT; i++) {
    Serial.printf(" CS%u:%+4d", (unsigned)(i + 1), delta[i]);
    if (abs(delta[i]) > peakMagnitude) {
      peakMagnitude = abs(delta[i]);
      strongest = i;
    }
  }
  Serial.printf(" | TOUCH:0x%02X NOISE:0x%02X GEN:0x%02X CAL:0x%02X INT:%u ALERT4:%s EDGES:%lu",
                touch, noise, general, cal, interruptBefore,
                digitalRead(PIN_ALERT) ? "HIGH" : "LOW",
                (unsigned long)alertEdges);
  if (strongest < 0) Serial.print(" | no strong deflection");
  else Serial.printf(" | STRONGEST: %cCS%u mag=%d",
                     delta[strongest] < 0 ? '-' : '+',
                     (unsigned)(strongest + 1), peakMagnitude);
  if (general & 0x20) Serial.print(" [CALIBRATION FAILURE]");
  if (general & 0x40) Serial.print(" [BASE COUNT ERROR]");
  if (noise & 0x3F) Serial.print(" [NOISE FLAG]");
  Serial.println();
}

void scanI2C() {
  Serial.println("\nScanning I2C (SDA=3, SCL=2)...");
  unsigned found = 0;
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission(true) == 0) {
      Serial.printf("FOUND I2C: 0x%02X%s\n", addr,
                    addr == CAP1206_ADDR ? " [CAP1206 expected address]" : "");
      ++found;
    }
  }
  if (!found) Serial.println("No I2C devices. Check wiring and 3.3 V.");
}

void recalibrate(uint8_t mask) {
  if (!sensorFound) {
    Serial.println("CAP1206 not detected; cannot calibrate.");
    return;
  }
  Serial.printf("\nRecalibration mask: 0x%02X. Keep ALL pads untouched.\n", mask);
  uint8_t pending;
  if (!readRegister(0x26, pending) ||
      !writeRegister(0x26, (pending & 0x3F) | mask)) {
    Serial.println("Calibration command FAILED (I2C).");
    return;
  }
  delay(800);
  uint8_t general = 0, cal = 0;
  if (!readRegister(0x02, general) || !readRegister(0x26, cal)) {
    Serial.println("Couldn't read calibration results.");
    return;
  }
  Serial.printf("General Status [0x02]: 0x%02X\n", general);
  Serial.printf("Calibration     [0x26]: 0x%02X\n", cal);
  showReg(0x2E, "Base Count Out of Limit");
  showReg(0x53, "CS4 Base Count");
  showReg(0x54, "CS5 Base Count");
  showReg(0xB4, "CS4 Cal MSB");
  showReg(0xB5, "CS5 Cal MSB");
  if ((general & 0x20) && (cal & mask))
    Serial.println("RESULT: Selected channel calibration FAILED.");
  else if (!(general & 0x20) && !(cal & mask))
    Serial.println("RESULT: Selected channels calibrated (no active failure).");
  else
    Serial.println("RESULT: Some calibration bits remain pending; inspect diagnostics.");
  clearInterrupt();
}

void restartI2C() {
  Wire.end();
  delay(50);
  startI2C();
  sensorFound = detectCAP1206(!plotMode);
  consecutiveFailures = 0;
}

void showHelp() {
  Serial.println("\n--- CapPad ESP32-C3 SuperMini commands (115200 baud) ---");
  Serial.println("p: plot signed CS1..CS6 with 0, +20, -20 guide lines");
  Serial.println("d: detailed signed readings + touch/noise/status/ALERT");
  Serial.println("i: full CAP1206 register diagnostics");
  Serial.println("a: calibrate CS4+CS5; A: calibrate all six (hands off!)");
  Serial.println("c: clear CAP1206 interrupt; s: I2C scan");
  Serial.println("t: min/max and +/-20 stats; z: reset stats");
  Serial.println("r: restart I2C; h: this help");
  Serial.println("No Bluetooth is used in this diagnostic sketch.\n");
}

void handleCommands() {
  while (Serial.available()) {
    char cmd = (char)Serial.read();
    if (cmd == '\r' || cmd == '\n' || cmd == ' ' || cmd == '\t') continue;
    if (cmd == 'p') {
      plotMode = true;
    } else if (cmd == 'd') {
      plotMode = false;
      Serial.println("Detailed diagnostics enabled.");
    } else if (cmd == 'i') {
      plotMode = false;
      showFullDiagnostics();
    } else if (cmd == 'a') {
      plotMode = false;
      recalibrate(0x18);
    } else if (cmd == 'A') {
      plotMode = false;
      recalibrate(0x3F);
    } else if (cmd == 'c') {
      plotMode = false;
      Serial.println(clearInterrupt() ? "Interrupt cleared." : "Interrupt clear FAILED.");
    } else if (cmd == 's') {
      plotMode = false;
      scanI2C();
    } else if (cmd == 't') {
      plotMode = false;
      showStats();
    } else if (cmd == 'z') {
      plotMode = false;
      resetStats();
      Serial.println("Statistics reset.");
    } else if (cmd == 'r') {
      plotMode = false;
      restartI2C();
      Serial.println(sensorFound ? "Sensor connected." : "Sensor not detected.");
    } else if (cmd == 'h') {
      plotMode = false;
      showHelp();
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  pinMode(PIN_ALERT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ALERT), onAlertFalling, FALLING);
  startI2C();
  resetStats();
  sensorFound = detectCAP1206(true);
  Serial.println("CapPad ESP32-C3: SDA=GPIO3 SCL=GPIO2 ALERT=GPIO4");
  Serial.println("Signed Serial Plotter enabled. Commands: i / d / p / a / A / s / t / z / c / r / h");
  if (!sensorFound) Serial.println("CAP1206 missing; try command s in Serial Monitor.");
}

void loop() {
  handleCommands();
  uint32_t now = millis();
  if (!sensorFound) {
    if (now - lastProbeTime >= 1500) {
      lastProbeTime = now;
      sensorFound = detectCAP1206(false);
      if (sensorFound && !plotMode) Serial.println("CAP1206 connected.");
    }
    delay(5);
    return;
  }
  if (now - lastSampleTime < SAMPLE_PERIOD_MS) return;
  lastSampleTime = now;

  int deltas[CHANNEL_COUNT] = {0};
  uint8_t touch = 0, noise = 0, general = 0, cal = 0, intBefore = 0;
  if (!readFrame(deltas, touch, noise, general, cal, intBefore)) {
    ++badFrames;
    ++consecutiveFailures;
    if (!plotMode) Serial.println("I2C frame failed.");
    if (consecutiveFailures >= 5) {
      restartI2C();
      if (!plotMode && !sensorFound) Serial.println("Sensor disconnected.");
    }
    return;
  }
  consecutiveFailures = 0;
  updateStats(deltas, touch, noise, general);
  if (plotMode) showPlot(deltas);
  else showDetail(deltas, touch, noise, general, cal, intBefore);
}