# Wiring Guide (Generated from the report + common Arduino practices)

The report shows these parts on the robot:
- Arduino Uno
- "2A Motor Shield"
- HC-05 Bluetooth module
- Auto-calibrated line sensor
- RC Micro Servo Motor (kicker)
- Digital Infrared Sensor
- Power bank / portable mobile charger

## ⚠️ Important note about pins
The report does not state the exact pin mapping for the "2A Motor Shield".
So the Arduino code is written with a *common* 2-motor driver interface (L298N/L293D-module style).

If your motor shield uses different pins, update the constants in the `.ino` file under:
`// PIN CONFIG (EDIT THIS)`

---

## Suggested default wiring (matches the generated code)

### Motor driver (L298N-style / generic 2A driver)
Left motor:
- ENA (PWM) -> D5
- IN1 -> D8
- IN2 -> D7

Right motor:
- ENB (PWM) -> D6
- IN3 -> D10
- IN4 -> D9

### Servo (kicker)
- Servo signal -> D11
- Servo VCC -> 5V (or external 5V supply)
- Servo GND -> GND (must share ground with Arduino)

### Line sensors (3-channel recommended)
Analog mode (default):
- Left sensor -> A0
- Center sensor -> A1
- Right sensor -> A2

If your sensor outputs DIGITAL signals, set `USE_ANALOG_LINE_SENSORS = false` and wire to digital pins.

### HC-05 Bluetooth (SoftwareSerial)
- HC-05 TXD -> Arduino D2 (BT_RX_PIN)
- HC-05 RXD <- Arduino D3 (BT_TX_PIN) **through a voltage divider** (Arduino TX is 5V)
- VCC -> 5V
- GND -> GND

---

## Bluetooth commands supported
Mode:
- `A` = Auto (line following)
- `M` = Manual (Bluetooth control)

Manual driving:
- `F` forward
- `B` backward
- `L` left (arc)
- `R` right (arc)
- `S` stop
- `K` kick

Report-style numeric controls:
- `1` forward(200,200) for 500ms
- `3` right(200,0) for 1500ms
- `4` left(0,200) for 1500ms
- `2` kick (servo 0 -> 180)

---

## Calibration tips
The report mentions calibration difficulty.

If you use analog line sensors:
- Keep `doCalibrationOnBoot = true`
- When you power on, for ~2.5 seconds move the robot so the sensors see both:
  - line color and background color
- If the robot follows the *wrong* color, toggle:
  - `LINE_IS_BLACK`
  - `BLACK_VALUE_IS_LOW`
