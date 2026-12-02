
import serial
import matplotlib.pyplot as plt
from collections import deque

# Connect to Arduino
ser = serial.Serial('COM6', 9600, timeout=1)

temperatures = []
time_values = []

counter = 0

plt.ion()

fig, ax = plt.subplots()

line, = ax.plot([], [], marker='o')

ax.set_title('Real-Time Temperature Monitoring')
ax.set_xlabel('Time (seconds)')
ax.set_ylabel('Temperature (°C)')
ax.grid(True)

print("Temperature monitoring started!")
print("Press Ctrl + C to stop.")

try:
    while True:

        data = ser.readline().decode(
            'utf-8', errors='ignore'
        ).strip()

        if data:
            try:
                temperature = float(data)

                counter += 2

                temperatures.append(temperature)
                time_values.append(counter)

                print(f"Temperature: {temperature} °C")

                line.set_data(time_values, temperatures)

                ax.relim()
                ax.autoscale_view()

                plt.pause(0.01)

            except ValueError:
                continue

except KeyboardInterrupt:
    print("\nMonitoring stopped.")

finally:
    ser.close()
    plt.ioff()
    plt.show()
