
/*
  CapPad - ESP32-C3 SuperMini
  CAP1206 + Bluetooth HID Mouse
  Adaptive thresholds and six electrodes

  CAP1206 -> ESP32-C3:
  SDA     -> GPIO3
  SCL     -> GPIO2
  ALERT#  -> GPIO4 (active LOW, open drain)
  VDD     -> 3V3 (regulated)
  GND     -> GND

  CS1 = LEFT CLICK
  CS2 = LEFT
  CS3 = DOWN
  CS4 = UP
  CS5 = RIGHT
  CS6 = RIGHT CLICK

  Libraries:
  HijelHID_BLEMouse
  NimBLE-Arduino 2.3.8+

  GPIO4 ALERT# logs falling-edge events, and each sample acknowledges INT.
  We deliberately still poll every 50ms because software gesture
  thresholds can be lower than CAP1206 interrupt thresholds.
*/

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <HijelHID_BLEMouse.h>

// ===== PIN CONFIGURATION =====

constexpr uint8_t SDA_PIN = 3;
constexpr uint8_t SCL_PIN = 2;
constexpr uint8_t ALERT_PIN = 4;
constexpr uint8_t CAP_ADDR = 0x28;

constexpr int CHANNELS = 6;
constexpr int SAMPLE_MS = 50;

constexpr int CAL_FRAMES = 40;
constexpr int RELEASE_FRAMES = 6;
constexpr int MOVE_CONFIRM = 2;
constexpr int CLICK_CONFIRM = 4;

// Per-input thresholds, carried over by action from the previous layout:
//  CS1 left-click=24, CS2 left=30, CS3 down=12,
//  CS4 up=12, CS5 right=12, CS6 right-click=24.
const int MIN_TOUCH[6] = {
  24, 30, 12, 12, 12, 24
};

// CAP1206 channel numbers are 1-based; array indices are 0-based.
constexpr int CS_LEFT_CLICK  = 0;  // CS1
constexpr int CS_LEFT        = 1;  // CS2
constexpr int CS_DOWN        = 2;  // CS3
constexpr int CS_UP          = 3;  // CS4
constexpr int CS_RIGHT       = 4;  // CS5
constexpr int CS_RIGHT_CLICK = 5;  // CS6
constexpr int CLICK_CHANNEL[2] = {CS_LEFT_CLICK, CS_RIGHT_CLICK};

// ===== BLUETOOTH =====

// Same HID configuration that worked,
// with a new name for the C3 device.

HijelBLEMouse bleMouse(
  "CapPad C3 Mouse",
  "CapPad",
  100,
  3,
  false
);

// ===== VARIABLES =====

bool clicksEnabled = true;
bool sensorFound = false;
bool wasPaired = false;
bool calibrated = false;
bool movementArmed = false;

float baseline[6] = {0};
float noiseLevel[6] = {0};
float calSum[6] = {0};
float calSq[6] = {0};

int touchSignal[6] = {0};
int threshold[6] = {0};

int calCount = 0;
int idleCount = 0;
int candidate = -1;
int confirmCount = 0;

bool clickReady[2] = {
  false, false
};

int clickReleaseFrames[2] = {
  0, 0
};

unsigned long lastDebugMs = 0;
unsigned long lastCalMs = 0;
unsigned long lastProbeMs = 0;
unsigned long lastI2CErrorMs = 0;

int consecutiveI2CErrors = 0;

// ALERT# is an active-LOW, open-drain signal from CAP1206.
// The ISR only records an event: all I2C processing stays in loop().
volatile uint32_t alertFallingEdges = 0;
volatile bool alertPending = false;
uint8_t lastTouchStatus = 0;
uint8_t lastINTBeforeClear = 0;
uint8_t lastAlertBeforeClear = HIGH;
bool lastAlertEvent = false;
uint32_t lastAlertSeenMs = 0;

void IRAM_ATTR onCAPAlert() {
  alertFallingEdges++;
  alertPending = true;
}

uint32_t alertCountSnapshot() {
  noInterrupts();
  uint32_t n = alertFallingEdges;
  interrupts();
  return n;
}

// ===== I2C INITIALIZATION =====

void setupI2C() {
  Wire.begin(SDA_PIN, SCL_PIN);

  // Slower speed for reliable communication
  Wire.setClock(50000);
  Wire.setTimeOut(100);
}

// ===== REGISTER READ WITH RETRIES =====

bool readReg(uint8_t reg, uint8_t &value) {

  for (int attempt = 0; attempt < 3; attempt++) {

    Wire.beginTransmission(CAP_ADDR);
    Wire.write(reg);

    if (Wire.endTransmission(true) == 0) {

      delayMicroseconds(200);

      if (
        Wire.requestFrom(
          (uint8_t)CAP_ADDR,
          (uint8_t)1
        ) == 1 &&
        Wire.available() >= 1
      ) {
        value = Wire.read();
        return true;
      }
    }

    delay(2);
  }

  return false;
}

// ===== REGISTER WRITE =====

bool writeReg(uint8_t reg, uint8_t value) {

  for (int attempt = 0; attempt < 3; attempt++) {

    Wire.beginTransmission(CAP_ADDR);
    Wire.write(reg);
    Wire.write(value);

    if (Wire.endTransmission(true) == 0)
      return true;

    delay(2);
  }

  return false;
}

// ===== CLEAR CAP1206 INTERRUPT =====

bool clearInterrupt() {

  uint8_t control;

  if (!readReg(0x00, control))
    return false;

  return writeReg(
    0x00,
    control & 0xFE
  );
}

// ===== CHECK CAP1206 =====

bool checkSensor() {

  uint8_t id = 0;

  if (readReg(0xFD, id) && id == 0x67) {
    // Enable touch/release interrupts on all six CS inputs.
    // Keep CAP1206 hardware thresholds as configured.
    if (!writeReg(0x27, 0x3F)) return false;
    clearInterrupt();
    return true;
  }

  return false;
}

// ===== READ SIX ELECTRODES =====

bool readFrame(
  int raw[6],
  uint8_t &noise
) {
  uint8_t control = 0;
  uint8_t status = 0;
  uint8_t before = digitalRead(ALERT_PIN);

  if (!readReg(0x00, control)) return false;
  if (!readReg(0x03, status)) return false;
  if (!readReg(0x0A, noise)) return false;

  for (int i = 0; i < CHANNELS; i++) {
    uint8_t value = 0;
    if (!readReg(0x10 + i, value)) return false;
    raw[i] = (int8_t)value;  // signed: -128 to +127
  }

  // CAP1206 acknowledges ALERT# by clearing bit 0 (INT) of 0x00.
  // Do this ONLY after reading touch status and six electrode deltas.
  if (!writeReg(0x00, control & 0xFE)) return false;

  // Atomically consume the edge recorded in our GPIO4 ISR.
  noInterrupts();
  bool pending = alertPending;
  alertPending = false;
  interrupts();

  lastTouchStatus = status & 0x3F;
  lastINTBeforeClear = control & 0x01;
  lastAlertBeforeClear = before;
  lastAlertEvent = pending || (before == LOW) || lastINTBeforeClear;
  if (lastAlertEvent) lastAlertSeenMs = millis();
  return true;
}

// ===== ADAPTIVE THRESHOLD =====

int getThreshold(int i) {

  int value = (int)ceilf(
    3.0f * noiseLevel[i] + 6.0f
  );

  if (value < MIN_TOUCH[i])
    value = MIN_TOUCH[i];

  if (value > 90)
    value = 90;

  return value;
}

// ===== GESTURE RESET =====

void resetCandidate() {
  candidate = -1;
  confirmCount = 0;
}

void disarm() {

  movementArmed = false;
  idleCount = 0;

  resetCandidate();

  for (int i = 0; i < 2; i++) {
    clickReady[i] = false;
    clickReleaseFrames[i] = 0;
  }
}

// ===== START CALIBRATION =====

void startCalibration() {

  calibrated = false;
  calCount = 0;

  disarm();

  for (int i = 0; i < CHANNELS; i++) {

    baseline[i] = 0;
    noiseLevel[i] = 1;

    calSum[i] = 0;
    calSq[i] = 0;

    threshold[i] = MIN_TOUCH[i];
    touchSignal[i] = 0;
  }

  Serial.println(
    "CALIBRATING: Keep all electrodes untouched"
  );
}

// ===== ADAPTIVE CALIBRATION =====

void calibrate(
  const int raw[6],
  uint8_t noise
) {

  bool largeDelta = false;

  for (int i = 0; i < CHANNELS; i++) {
    if (abs(raw[i]) > 20)
      largeDelta = true;
  }

  if (largeDelta) {

    calCount = 0;

    for (int i = 0; i < CHANNELS; i++) {
      calSum[i] = 0;
      calSq[i] = 0;
    }
  }

  else if ((noise & 0x3F) == 0) {

    for (int i = 0; i < CHANNELS; i++) {

      calSum[i] += raw[i];

      calSq[i] +=
        (float)raw[i] * raw[i];
    }

    calCount++;
  }

  if (millis() - lastCalMs >= 1000) {

    lastCalMs = millis();

    Serial.printf(
      "CAL %d/%d | Noise=0x%02X | RAW:",
      calCount,
      CAL_FRAMES,
      noise
    );

    for (int i = 0; i < CHANNELS; i++) {
      Serial.print(" ");
      Serial.print(raw[i]);
    }

    Serial.println();
  }

  if (calCount < CAL_FRAMES)
    return;

  for (int i = 0; i < CHANNELS; i++) {

    float mean = calSum[i] / calCount;

    float variance =
      calSq[i] / calCount - mean * mean;

    if (variance < 0)
      variance = 0;

    baseline[i] = mean;

    noiseLevel[i] = fmaxf(
      0.8f,
      sqrtf(variance)
    );

    threshold[i] = getThreshold(i);
  }

  calibrated = true;

  disarm();

  Serial.println("CALIBRATION COMPLETE");

  Serial.println(
    "Release electrodes briefly to arm controls"
  );
}

// ===== DEBUG READINGS =====

void printDebug(
  const int raw[6],
  const char *state
) {

  if (millis() - lastDebugMs < 400)
    return;

  lastDebugMs = millis();

  Serial.print("RAW:");

  for (int i = 0; i < CHANNELS; i++) {
    Serial.print(" ");
    Serial.print(raw[i]);
  }

  Serial.print(" | SIG:");

  for (int i = 0; i < CHANNELS; i++) {
    Serial.print(" ");
    Serial.print(touchSignal[i]);
  }

  Serial.print(" | TH:");

  for (int i = 0; i < CHANNELS; i++) {
    Serial.print(" ");
    Serial.print(threshold[i]);
  }

  Serial.print(" | ");
  Serial.print(state);

  Serial.print(" | READY=");
  Serial.print(
    movementArmed ? "Y" : "N"
  );

  Serial.print(" C5=");
  Serial.print(
    clickReady[0] ? "Y" : "N"
  );

  Serial.print(" C6=");
  Serial.print(clickReady[1] ? "Y" : "N");

  Serial.printf(
    " | ALERT4=%s EDGE=%lu EVENT=%c INT=%u TOUCH=0x%02X\n",
    digitalRead(ALERT_PIN) == LOW ? "LOW" : "HIGH",
    (unsigned long)alertCountSnapshot(),
    lastAlertEvent ? 'Y' : 'N',
    lastINTBeforeClear,
    lastTouchStatus
  );
}

// ===== ALERT + CAP1206 REGISTER DIAGNOSTICS =====

void printAlertDiagnostics() {
  Serial.println("\n===== CAP1206 ALERT / I2C STATUS =====");
  Serial.printf("Pins: SDA=GPIO%u SCL=GPIO%u ALERT#=GPIO%u Address=0x%02X\n",
                SDA_PIN, SCL_PIN, ALERT_PIN, CAP_ADDR);
  Serial.printf("ALERT#=%s FALLING_EDGES=%lu LAST_EVENT=%s\n",
                digitalRead(ALERT_PIN) == LOW ? "LOW" : "HIGH",
                (unsigned long)alertCountSnapshot(),
                lastAlertEvent ? "YES" : "NO");
  Serial.printf("BLE paired=%s CAP1206 found=%s calibrated=%s\n",
                bleMouse.isPaired() ? "YES" : "NO",
                sensorFound ? "YES" : "NO",
                calibrated ? "YES" : "NO");

  const uint8_t regs[] = {0xFD, 0x00, 0x02, 0x03, 0x0A, 0x21, 0x26, 0x27, 0x2E};
  const char *names[] = {"Product ID", "Main Control", "General Status",
                        "Touch Status", "Noise Flags", "Enabled Inputs",
                        "Calibration Status", "Interrupt Enable", "Base Count Fault"};
  for (unsigned i = 0; i < sizeof(regs) / sizeof(regs[0]); i++) {
    uint8_t value;
    if (readReg(regs[i], value)) {
      Serial.printf("%-21s [0x%02X] = 0x%02X\n", names[i], regs[i], value);
    } else {
      Serial.printf("%-21s [0x%02X] = READ ERROR\n", names[i], regs[i]);
    }
  }
  Serial.println("=======================================");
}

// ===== SETUP =====

void setup() {

  Serial.begin(115200);
  delay(1200);

  pinMode(ALERT_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ALERT_PIN), onCAPAlert, FALLING);
  setupI2C();

  sensorFound = checkSensor();

  if (sensorFound) {
    Serial.println(
      "CAP1206 FOUND (0x67)"
    );
  }

  else {
    Serial.println(
      "CAP1206 NOT FOUND"
    );

    Serial.println(
      "Check SDA GPIO3, SCL GPIO2, 3.3V, GND and pull-ups"
    );
  }

  bleMouse.setLogLevel(
    HIDLogLevel::Normal
  );

  bleMouse.begin();

  // Do not automatically clear BLE bonds.

  startCalibration();

  Serial.println(
    "Bluetooth: CapPad C3 Mouse"
  );

  Serial.println("Pins: SDA3 SCL2 ALERT4 (active LOW)");
  Serial.println("Commands: m=mouse test, c=calibrate, k=clicks, i=ALERT status");
}

// ===== MAIN LOOP =====

void loop() {

  // ===== SERIAL COMMANDS =====

  if (Serial.available()) {

    char cmd = Serial.read();

    if (cmd == 'm' || cmd == 'M') {

      if (bleMouse.isPaired()) {

        Serial.println(
          "BLE TEST: Moving right 300"
        );

        bleMouse.moveTo(
          300,
          0,
          1500
        );

        Serial.println(
          "BLE TEST FINISHED"
        );
      }

      else {
        Serial.println("BLE not paired");
      }
    }

    else if (cmd == 'c' || cmd == 'C') {

      if (sensorFound)
        clearInterrupt();

      startCalibration();
    }

    else if (cmd == 'i' || cmd == 'I') {
      printAlertDiagnostics();
    }

    else if (cmd == 'k' || cmd == 'K') {

      clicksEnabled = !clicksEnabled;

      Serial.println(
        clicksEnabled
          ? "CLICKS ON"
          : "CLICKS OFF"
      );
    }
  }

  // ===== BLE CONNECTION =====

  if (!bleMouse.isPaired()) {
    if (wasPaired) {
      Serial.println("BLE DISCONNECTED");
      disarm();
    }
    wasPaired = false;
    // Continue sampling and showing ALERT diagnostics even while unpaired.
  }

  else if (!wasPaired) {

    wasPaired = true;

    Serial.println("BLE PAIRED");

    if (sensorFound)
      clearInterrupt();

    startCalibration();
  }

  // ===== CAP1206 RECOVERY =====

  if (!sensorFound) {

    if (millis() - lastProbeMs >= 1500) {

      lastProbeMs = millis();

      sensorFound = checkSensor();

      if (sensorFound) {

        Serial.println(
          "CAP1206 RECONNECTED"
        );

        startCalibration();
      }

      else {

        Serial.println(
          "Still no CAP1206: check wiring and pull-ups"
        );
      }
    }

    delay(100);
    return;
  }

  // ===== READ SENSOR =====

  int raw[6];
  uint8_t noise = 0;

  if (!readFrame(raw, noise)) {

    consecutiveI2CErrors++;

    disarm();

    if (
      millis() - lastI2CErrorMs >= 1000
    ) {
      lastI2CErrorMs = millis();

      Serial.printf(
        "I2C ERROR (consecutive=%d)\n",
        consecutiveI2CErrors
      );
    }

    if (consecutiveI2CErrors >= 8) {

      // Recover I2C bus
      Wire.end();

      delay(10);

      setupI2C();

      consecutiveI2CErrors = 0;

      sensorFound = checkSensor();

      if (sensorFound)
        startCalibration();
    }

    delay(SAMPLE_MS);
    return;
  }

  consecutiveI2CErrors = 0;

  // ===== CALIBRATION =====

  if (!calibrated) {

    calibrate(raw, noise);

    delay(SAMPLE_MS);
    return;
  }

  // Never emit BLE HID input until the computer is paired.
  // Serial diagnostics still run while waiting for pairing.
  if (!bleMouse.isPaired()) {
    printDebug(raw, "BLE WAITING FOR PAIR");
    delay(SAMPLE_MS);
    return;
  }

  // ===== ADAPTIVE SIGNAL PROCESSING =====

  bool quiet =
    ((noise & 0x3F) == 0);

  for (int i = 0; i < CHANNELS; i++) {

    float diff =
      (float)raw[i] - baseline[i];

    touchSignal[i] = diff > 0
      ? (int)lroundf(diff)
      : 0;

    threshold[i] = getThreshold(i);

    int releaseLevel =
      threshold[i] / 2;

    if (releaseLevel < 6)
      releaseLevel = 6;

    if (
      touchSignal[i] >= releaseLevel
    ) {
      quiet = false;
    }
  }

  // ===== NOISE FILTER =====

  if ((noise & 0x3F) != 0) {

    resetCandidate();

    printDebug(
      raw,
      "NOISE - IGNORED"
    );

    delay(SAMPLE_MS);
    return;
  }

  // ===== INDEPENDENT CLICK RE-ARMING =====

  for (int j = 0; j < 2; j++) {

    int index = CLICK_CHANNEL[j];

    int releaseLevel =
      threshold[index] / 2;

    if (releaseLevel < 6)
      releaseLevel = 6;

    if (
      touchSignal[index] < releaseLevel
    ) {

      if (
        clickReleaseFrames[j] <
        RELEASE_FRAMES
      ) {
        clickReleaseFrames[j]++;
      }

      if (
        clickReleaseFrames[j] >=
        RELEASE_FRAMES
      ) {
        clickReady[j] = true;
      }
    }

    else {
      clickReleaseFrames[j] = 0;
    }
  }

  // ===== IDLE LEARNING =====

  if (quiet) {

    for (int i = 0; i < CHANNELS; i++) {

      float error =
        (float)raw[i] - baseline[i];

      if (fabsf(error) <= 10.0f) {

        baseline[i] +=
          0.01f * error;

        noiseLevel[i] +=
          0.03f *
          (fabsf(error) - noiseLevel[i]);

        if (noiseLevel[i] < 0.5f)
          noiseLevel[i] = 0.5f;
      }
    }

    if (idleCount < RELEASE_FRAMES)
      idleCount++;

    if (idleCount >= RELEASE_FRAMES)
      movementArmed = true;

    resetCandidate();

    printDebug(raw, "IDLE");

    delay(SAMPLE_MS);
    return;
  }

  idleCount = 0;

  if (!movementArmed) {

    printDebug(
      raw,
      "WAITING FOR RELEASE"
    );

    delay(SAMPLE_MS);
    return;
  }

  // ===== STRONGEST ELECTRODE =====

  int best = 0;

  for (int i = 1; i < CHANNELS; i++) {

    if (
      touchSignal[i] >
      touchSignal[best]
    ) {
      best = i;
    }
  }

  int runnerUp = 0;

  for (int i = 0; i < CHANNELS; i++) {

    if (
      i != best &&
      touchSignal[i] > runnerUp
    ) {
      runnerUp = touchSignal[i];
    }
  }

  int peak = touchSignal[best];

  // Reject weak or ambiguous touches

  if (
    peak < threshold[best] ||
    peak < runnerUp + 8 ||
    peak * 100 < runnerUp * 120
  ) {

    resetCandidate();

    printDebug(
      raw,
      "WEAK / AMBIGUOUS"
    );

    delay(SAMPLE_MS);
    return;
  }

  // ===== TOUCH CONFIRMATION =====

  if (candidate == best) {

    if (confirmCount < 100)
      confirmCount++;
  }

  else {
    candidate = best;
    confirmCount = 1;
  }

  // ===== CURSOR MOVEMENT =====

  if (best == CS_LEFT || best == CS_RIGHT ||
      best == CS_UP || best == CS_DOWN) {

    if (confirmCount >= MOVE_CONFIRM) {

      int speed =
        5 + (peak - threshold[best]) / 6;

      if (speed < 5)
        speed = 5;

      if (speed > 22)
        speed = 22;

      int dx = 0;
      int dy = 0;

      if (best == CS_LEFT)
        dx = -speed;  // CS2: LEFT

      if (best == CS_RIGHT)
        dx = speed;   // CS5: RIGHT

      if (best == CS_UP)
        dy = -speed;  // CS4: UP

      if (best == CS_DOWN)
        dy = speed;   // CS3: DOWN

      // Same working BLE movement method

      bleMouse.moveTo(
        dx,
        dy,
        60
      );

      const char *actions[6] = {
        "LEFT CLICK", "LEFT", "DOWN", "UP", "RIGHT", "RIGHT CLICK"
      };

      printDebug(
        raw,
        actions[best]
      );
    }

    else {
      printDebug(
        raw,
        "CONFIRMING MOVE"
      );
    }
  }

  // ===== LEFT AND RIGHT CLICK =====

  else {

    // Click buttons are CS1 and CS6 (not adjacent channels).
    int clickIndex = (best == CS_LEFT_CLICK) ? 0 : 1;

    if (
      confirmCount >= CLICK_CONFIRM &&
      clicksEnabled &&
      clickReady[clickIndex]
    ) {

      if (best == CS_LEFT_CLICK) {

        bleMouse.click(
          MouseButton::Left,
          40
        );

        Serial.println("LEFT CLICK");
      }

      else {

        bleMouse.click(
          MouseButton::Right,
          40
        );

        Serial.println("RIGHT CLICK");
      }

      clickReady[clickIndex] = false;
      clickReleaseFrames[clickIndex] = 0;
    }

    printDebug(
      raw,
      "CLICK CHANNEL"
    );
  }

  delay(SAMPLE_MS);
}