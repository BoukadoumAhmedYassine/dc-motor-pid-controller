from collections import deque
import serial
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
from matplotlib.widgets import TextBox

PORT = "COM4"
BAUD = 115200
MAX_POINTS = 200

ser = serial.Serial(PORT, BAUD, timeout=0.05)

t_data = deque(maxlen=MAX_POINTS)
target_data = deque(maxlen=MAX_POINTS)
rpm_data = deque(maxlen=MAX_POINTS)
pwm_data = deque(maxlen=MAX_POINTS)
step = 0

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 6), sharex=True)
plt.subplots_adjust(bottom=0.18, hspace=0.25)

line_target, = ax1.plot([], [], "b--", label="Target RPM")
line_rpm, = ax1.plot([], [], "r", label="Actual RPM")
ax1.set_ylabel("Speed (RPM)")
ax1.set_title("DC Motor PID Controller")
ax1.set_ylim(0, 1500)
ax1.grid(True)
ax1.legend(loc="upper left")

line_pwm, = ax2.plot([], [], "g", label="PWM (0-255)")
ax2.set_ylabel("PWM")
ax2.set_xlabel("Samples (50 ms)")
ax2.set_ylim(0, 265)
ax2.grid(True)
ax2.legend(loc="upper left")

def send_setpoint(text):
    try:
        val = float(text.strip())
        if 0 <= val <= 2000:
            ser.write(f"{val}\n".encode())
    except ValueError:
        pass

ax_box = plt.axes([0.25, 0.04, 0.25, 0.06])
text_box = TextBox(ax_box, "Target RPM: ", initial="800")
text_box.on_submit(send_setpoint)

def update(i):
    global step
    while ser.in_waiting:
        raw = ser.readline().decode(errors="ignore").strip()
        parts = raw.split(",")
        if len(parts) == 3:
            try:
                target_val = float(parts[0].split(":")[1])
                rpm_val = float(parts[1].split(":")[1])
                pwm_val = float(parts[2].split(":")[1])
                t_data.append(step)
                target_data.append(target_val)
                rpm_data.append(rpm_val)
                pwm_data.append(pwm_val)
                step += 1
            except (ValueError, IndexError):
                pass

    if t_data:
        line_target.set_data(t_data, target_data)
        line_rpm.set_data(t_data, rpm_data)
        line_pwm.set_data(t_data, pwm_data)
        ax1.set_xlim(t_data[0], max(t_data[-1], MAX_POINTS))

    return line_target, line_rpm, line_pwm

ani = FuncAnimation(fig, update, interval=50)

try:
    plt.show()
finally:
    ser.close()
