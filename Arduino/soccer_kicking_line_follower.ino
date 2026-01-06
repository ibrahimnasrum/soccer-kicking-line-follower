/*
  Soccer Kicking – Line Following Robot (Arduino + HC-05 + Servo)

  Rebuilt from the project report:
  - Arduino Uno + "2A Motor Shield" + HC-05 Bluetooth + auto-calibrated line sensor + RC micro servo
  - Bluetooth flow includes cases: '4' left(0,200), '1' forward(200,200), '3' right(200,0), '2' kick
  - Kick sequence shown: myservo.write(0); delay(1000); myservo.write(180); delay(1000);

  IMPORTANT:
  The report does NOT specify the exact motor shield model/pin mapping.
  This sketch assumes a common 2-motor driver style interface (L298N/L293D module style):
    - Left motor: IN1, IN2, ENA (PWM)
    - Right motor: IN3, IN4, ENB (PWM)
  If your "2A Motor Shield" uses different pins, edit the PIN CONFIG section.

  Modes:
  - AUTO: line following
  - MANUAL: Bluetooth control (HC-05)
*/

#include <Servo.h>
#include <SoftwareSerial.h>

// ==========================
// PIN CONFIG (EDIT THIS)
// ==========================

// ---- Motor driver pins (common L298N-style) ----
const int PIN_ENA = 5;   // PWM for left motor
const int PIN_IN1 = 8;   // left motor direction
const int PIN_IN2 = 7;

const int PIN_ENB = 6;   // PWM for right motor
const int PIN_IN3 = 9;   // right motor direction
const int PIN_IN4 = 10;

// ---- Servo (kicker) ----
const int PIN_SERVO = 11;

// ---- Line sensor pins ----
// If your "auto-calibrated line sensor" outputs DIGITAL signals, set USE_ANALOG_LINE_SENSORS = false
// and wire sensors to digital pins instead.
// Default here uses ANALOG pins A0/A1/A2.
const bool USE_ANALOG_LINE_SENSORS = true;
const int PIN_LINE_L = A0;
const int PIN_LINE_C = A1;
const int PIN_LINE_R = A2;

// ---- Optional digital infrared sensor (obstacle/ball detect) ----
// The report shows a "Digital Infrared Sensor" but no control logic detail.
// You can enable this if you want the robot to stop when something is detected.
const bool USE_OBSTACLE_SENSOR = false;
const int PIN_OBSTACLE = 4; // digital input

// ---- Bluetooth (HC-05) ----
// HC-05 TXD -> Arduino RX (BT_RX_PIN)
// HC-05 RXD <- Arduino TX (BT_TX_PIN) (use voltage divider! HC-05 RX is 3.3V logic)
const int BT_RX_PIN = 2; // Arduino receives from HC-05 TXD
const int BT_TX_PIN = 3; // Arduino sends to HC-05 RXD
SoftwareSerial BT(BT_RX_PIN, BT_TX_PIN);

// ==========================
// BEHAVIOR TUNING
// ==========================
enum Mode { MODE_AUTO, MODE_MANUAL };
Mode mode = MODE_AUTO;

// Motor speeds (0-255)
int baseSpeed = 180;         // normal forward speed in AUTO
int turnBoost = 70;          // how strongly to correct left/right
int manualSpeed = 200;       // default manual speed

// Line interpretation
// Reflectance sensors often read "black" as lower value and "white" as higher,
// but it depends on your board. Use these toggles to match your sensor.
const bool LINE_IS_BLACK = true;        // line color
const bool BLACK_VALUE_IS_LOW = true;   // true if analog value is lower on black

// Calibration (AUTO)
bool doCalibrationOnBoot = true;
unsigned long calibrationMs = 2500;

// Servo kick angles (from report flowchart: 0 -> 180)
int servoRestAngle = 0;
int servoKickAngle = 180;
int servoDelayMs = 1000;

// ==========================
// INTERNALS
// ==========================
Servo kicker;

int lineMin[3] = {1023, 1023, 1023};
int lineMax[3] = {0, 0, 0};
int lineThresh[3] = {512, 512, 512};

int lastLineError = 0; // -1 (left), 0 (center), +1 (right)

// --------------------------
// Motor helpers
// --------------------------
static int clamp255(int v) {
  if (v < 0) return 0;
  if (v > 255) return 255;
  return v;
}

void setMotorRaw(int inA, int inB, int enPin, int speedSigned) {
  // speedSigned: -255..+255
  int speedAbs = clamp255(abs(speedSigned));
  if (speedSigned >= 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
  }
  analogWrite(enPin, speedAbs);
}

void driveSigned(int leftSigned, int rightSigned) {
  setMotorRaw(PIN_IN1, PIN_IN2, PIN_ENA, leftSigned);
  setMotorRaw(PIN_IN3, PIN_IN4, PIN_ENB, rightSigned);
}

// Functions that match the report’s “forward(leftPower,rightPower)” style (0..255)
void forward(int leftPower, int rightPower) {
  driveSigned(clamp255(leftPower), clamp255(rightPower));
}
void backward(int leftPower, int rightPower) {
  driveSigned(-clamp255(leftPower), -clamp255(rightPower));
}
void stopMove() {
  driveSigned(0, 0);
}
void leftTurn(int leftPower, int rightPower) {
  // left(0,200) in report = left motor 0, right motor 200 (gentle left arc)
  forward(leftPower, rightPower);
}
void rightTurn(int leftPower, int rightPower) {
  // right(200,0) in report = left motor 200, right motor 0 (gentle right arc)
  forward(leftPower, rightPower);
}

// --------------------------
// Sensor reading + calibration
// --------------------------
int readLineAnalog(int pin) {
  return analogRead(pin);
}

bool analogValueIsLine(int value, int threshold) {
  // Determine whether the sensor is "on the line"
  // If line is black: line condition is "value indicates black" depending on BLACK_VALUE_IS_LOW.
  bool isBlack = BLACK_VALUE_IS_LOW ? (value < threshold) : (value > threshold);
  return LINE_IS_BLACK ? isBlack : !isBlack;
}

void calibrateLineSensors() {
  if (!USE_ANALOG_LINE_SENSORS) return;

  unsigned long t0 = millis();
  while (millis() - t0 < calibrationMs) {
    int vL = readLineAnalog(PIN_LINE_L);
    int vC = readLineAnalog(PIN_LINE_C);
    int vR = readLineAnalog(PIN_LINE_R);

    int vals[3] = {vL, vC, vR};
    for (int i = 0; i < 3; i++) {
      if (vals[i] < lineMin[i]) lineMin[i] = vals[i];
      if (vals[i] > lineMax[i]) lineMax[i] = vals[i];
    }
    delay(5);
  }

  for (int i = 0; i < 3; i++) {
    lineThresh[i] = (lineMin[i] + lineMax[i]) / 2;
  }
}

// --------------------------
// Kicker
// --------------------------
void kick() {
  // From report Bluetooth flow: write(0) -> delay(1000) -> write(180) -> delay(1000)
  kicker.write(servoRestAngle);
  delay(servoDelayMs);
  kicker.write(servoKickAngle);
  delay(servoDelayMs);
  // optional: return to rest
  kicker.write(servoRestAngle);
}

// --------------------------
// AUTO: Line following logic (3 sensors)
// --------------------------
void autoLineFollowStep() {
  bool onL = false, onC = false, onR = false;

  if (USE_ANALOG_LINE_SENSORS) {
    int vL = readLineAnalog(PIN_LINE_L);
    int vC = readLineAnalog(PIN_LINE_C);
    int vR = readLineAnalog(PIN_LINE_R);
    onL = analogValueIsLine(vL, lineThresh[0]);
    onC = analogValueIsLine(vC, lineThresh[1]);
    onR = analogValueIsLine(vR, lineThresh[2]);
  } else {
    // If digital sensors: HIGH/LOW meaning depends on your sensor board
    // Edit if needed.
    onL = (digitalRead(PIN_LINE_L) == HIGH);
    onC = (digitalRead(PIN_LINE_C) == HIGH);
    onR = (digitalRead(PIN_LINE_R) == HIGH);
  }

  // Optional obstacle behavior
  if (USE_OBSTACLE_SENSOR) {
    int obs = digitalRead(PIN_OBSTACLE);
    if (obs == HIGH) {
      stopMove();
      return;
    }
  }

  // Determine error: -1 left, 0 center, +1 right
  int error = 0;

  if (onC && !onL && !onR) error = 0;
  else if (onL && !onR) error = -1;
  else if (onR && !onL) error = +1;
  else if (!onL && !onC && !onR) error = lastLineError; // lost line: continue last correction
  else error = 0; // fallback for "all on" or noisy readings

  lastLineError = error;

  int left = baseSpeed;
  int right = baseSpeed;

  if (error < 0) {
    // steer left: slow left, speed up right
    left = baseSpeed - turnBoost;
    right = baseSpeed + turnBoost;
  } else if (error > 0) {
    // steer right: speed up left, slow right
    left = baseSpeed + turnBoost;
    right = baseSpeed - turnBoost;
  }

  forward(clamp255(left), clamp255(right));
}

// --------------------------
// MANUAL: Bluetooth control
// --------------------------
void handleBluetoothChar(char c) {
  // Mode switching
  if (c == 'A' || c == 'a') { mode = MODE_AUTO; stopMove(); return; }
  if (c == 'M' || c == 'm') { mode = MODE_MANUAL; stopMove(); return; }

  // Kick (common)
  if (c == 'K' || c == 'k') { kick(); return; }

  // Common gamepad-like controls
  if (c == 'F' || c == 'f') { forward(manualSpeed, manualSpeed); return; }
  if (c == 'B' || c == 'b') { backward(manualSpeed, manualSpeed); return; }
  if (c == 'L' || c == 'l') { forward(0, manualSpeed); return; }
  if (c == 'R' || c == 'r') { forward(manualSpeed, 0); return; }
  if (c == 'S' || c == 's') { stopMove(); return; }

  // Report flowchart uses numeric "cases":
  // case '4' => left(0,200) delay(1500)
  // case '1' => forward(200,200) delay(500)
  // case '3' => right(200,0) delay(1500)
  // case '2' => servo kick sequence
  switch (c) {
    case '4':
      leftTurn(0, 200);
      delay(1500);
      stopMove();
      break;
    case '1':
      forward(200, 200);
      delay(500);
      stopMove();
      break;
    case '3':
      rightTurn(200, 0);
      delay(1500);
      stopMove();
      break;
    case '2':
      kick();
      break;
    default:
      // ignore unknown
      break;
  }
}

// --------------------------
// Arduino setup/loop
// --------------------------
void setup() {
  pinMode(PIN_ENA, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);

  pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);

  if (!USE_ANALOG_LINE_SENSORS) {
    pinMode(PIN_LINE_L, INPUT);
    pinMode(PIN_LINE_C, INPUT);
    pinMode(PIN_LINE_R, INPUT);
  }

  if (USE_OBSTACLE_SENSOR) {
    pinMode(PIN_OBSTACLE, INPUT);
  }

  kicker.attach(PIN_SERVO);
  kicker.write(servoRestAngle);

  Serial.begin(9600);
  BT.begin(9600);

  stopMove();

  if (doCalibrationOnBoot && USE_ANALOG_LINE_SENSORS) {
    // During calibration, move the robot so sensors see both line + background.
    calibrateLineSensors();
  }

  // Start in AUTO by default (matches typical competition use)
  mode = MODE_AUTO;
}

void loop() {
  // Read Bluetooth anytime (even in AUTO) so you can switch modes remotely.
  while (BT.available() > 0) {
    char c = (char)BT.read();
    handleBluetoothChar(c);
  }

  if (mode == MODE_AUTO) {
    autoLineFollowStep();
    delay(10);
  } else {
    // Manual mode: do nothing unless commands arrive.
    delay(10);
  }
}
