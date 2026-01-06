# Soccer Kicking – Line Following Robot (Arduino + Bluetooth)

A mechatronics workshop project: a robot car that can **follow a line autonomously** and also be driven in **manual mode via Bluetooth**, with a **kicking mechanism** to kick a ball.

> Built for Mechatronics Engineering (MCTA 1101), International Islamic University Malaysia (IIUM).  
> Project type: Line-following + obstacle/arena tasks + ball kicking.

---

## Features

- **Autonomous mode**
  - Follows a line (black/white surface tracking using IR line sensors)
  - Motor speed + steering controlled by Arduino-based logic
- **Manual mode (Bluetooth)**
  - Control from a mobile phone using **HC-05** Bluetooth module
- **Kicking mechanism**
  - Uses a **micro servo** to perform kicking action

---

## System Overview

The robot uses an **Arduino Uno** as the main controller. Movement is driven by **DC gear motors** (via a motor driver/shield). A **line sensor** provides surface detection for line tracking. A **servo motor** actuates the kicking mechanism.

Reference diagrams (from report):
- Flowcharts: Autonomous + Bluetooth mode logic (see report page 4)
- Mechanical/logic diagrams (see report page 5)
- Hardware-labeled robot photo (see report page 6)

---

## Hardware Components

Based on the build shown in the report, typical parts include:

- Arduino Uno
- Motor driver / motor shield (noted as “2A Motor Shield”)
- DC gear motors + wheels (Tamiya tire/twin gearbox)
- IR line sensor(s) / auto-calibrated line sensor
- Digital infrared sensor (additional sensing)
- HC-05 Bluetooth module
- RC micro servo motor (kicking)
- Chassis, breadboard, jumper wires
- Power source (portable power bank / battery pack)

---

## Repository Structure (recommended)

Even if you’re rebuilding the code, use a clean repo layout like this:


---

## Setup (Arduino IDE)

1. Install **Arduino IDE**
2. Connect Arduino Uno via USB
3. Select the correct board and port:
   - Board: **Arduino Uno**
   - Port: your connected COM/tty port
4. Open:
   `Arduino/soccer_kicking_line_follower/soccer_kicking_line_follower.ino`
5. Upload to board

---

## How It Works (high-level)

### Autonomous Mode
- Reads line sensor values
- Adjusts left/right motor speeds to stay on track
- Uses delays/thresholds based on calibration values

### Bluetooth Mode
- Receives commands over HC-05 (Serial)
- Maps commands to motor actions (forward/back/left/right/stop)
- Servo command triggers “kick”

> The report mentions both modes and includes separate flowcharts for each mode.

---

## Calibration Tips (important)

The report notes calibration as a major challenge.

- Calibrate line sensors on the **same surface** used in competition/testing
- Record sensor readings on:
  - line color (black)  
  - background color (white)  
- Choose thresholds that clearly separate the two
- Test curves repeatedly and tune turning response

---

## Known Limitations (from report)

- Difficulties achieving perfect sensor calibration
- Some curves are not followed efficiently
- Bluetooth connectivity issues (Arduino ↔ phone)
- Path should be flat and obstacle-free for best performance
- Wiring reliability issues (old/broken wires)
- Paper ball not shaped well → harder to kick

---

## Suggested Improvements

- Improve sensor calibration workflow before competition
- Prefer a power bank for longer run time
- Better kicking mechanism materials for stronger kick
- Improve line sensor code to handle bends more smoothly
- Avoid over-turning during obstacle avoidance
- Shorten/secure wiring for stability

---

## Credits

**Group 6 – Section 1**
- Ibrahim Bin Nasrum
- Adam Mikhail Bin Khairul Effendy
- Ahmad Zarady Bin Zulkefely

---


