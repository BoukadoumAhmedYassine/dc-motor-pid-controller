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

## Results

<img width="660" height="444" alt="image" src="https://github.com/user-attachments/assets/2b86d2a9-ca03-4b53-a9b4-fb8b2d073c52" />

*Steady-state tracking at 900 RPM with an external mechanical load applied around sample 500 — PWM automatically ramps from ~115 to ~145 to maintain target speed.*

## Simulink Model

<img width="944" height="437" alt="image" src="https://github.com/user-attachments/assets/015f6d62-4d5a-4a29-9a2e-2f6f366cf7ad" />

First-order plant model G(s) = 6.7 / (0.1s + 1) estimated from an open-loop step test (PWM = 150), running with the same 20 Hz discrete PI controller (Kp = 0.08, Ki = 0.35, 0-255 clamping) and 0.25z / (z - 0.75) EMA filter in feedback

<img width="871" height="548" alt="image" src="https://github.com/user-attachments/assets/2aeb413a-bb78-4eea-9c9c-9dd3cf66e321" />

Simulated 0 -> 600 RPM step response. Settling time (~1.0-1.5 s) is close to the real motor, without the small ~8% startup overshoot caused by gearbox friction and sensor pulse delay on the actual rig.
