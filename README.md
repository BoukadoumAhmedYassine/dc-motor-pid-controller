# dc-motor-pid-controller

Closed-loop DC motor speed control with Arduino Uno (C++) L298N TCRT5000 sensor and a Python live plotter.

Video of the whole project in practice: https://www.youtube.com/watch?v=trNXbGE55_8

## Components
- Arduino Uno
- 12V DC motor
- L298N motor driver
- TCRT5000 IR sensor with a hand made 4-blade disc on the shaft

## Wiring
- D9 -> L298N ENA (PWM)
- D8, D7 -> L298N IN1, IN2 (direction)
- D2 -> TCRT5000 DO (interrupt)
- Shared GND between Arduino, L298N, and 12V supply

## How it works
- The TCRT5000 triggers an interrupt on D2 every time a blade passes (2 ms debounce).
- The Arduino keeps the last 4 pulse times to measure one full rotation and calculates RPM and smooths it with an EMA filter.
- A PI loop (`Kp = 0.08`, `Ki = 0.35`, `Kd = 0.0`) runs every 50 ms with integral clamping (`255 / Ki`) to prevent windup, updating PWM to hold the target RPM. `Kd` is intentionally set to `0` to avoid amplifying quantization noise from the 4-blade optical disc.

## How to run
1. Upload the `.ino` file from `Firmware/` to the Arduino Uno.
2. Install `pyserial` and `matplotlib` (`pip install pyserial matplotlib`).
3. Set your COM port in `Dashboard/pid_dashboard.py` and run the script.
<img width="660" height="444" alt="image" src="https://github.com/user-attachments/assets/2b86d2a9-ca03-4b53-a9b4-fb8b2d073c52" />

*Steady-state tracking at 900 RPM with an external mechanical load applied around sample 500 — PWM automatically ramps from ~115 to ~145 to maintain target speed.*
