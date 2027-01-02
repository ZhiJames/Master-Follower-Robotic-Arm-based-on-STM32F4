import serial
import csv

port = "/dev/cu.usbmodem11403"
baudrate = 115200

with serial.Serial(port, baudrate, timeout=1) as ser:
    with open("data/trajectory_test.csv", "w", newline="") as file:
        write = csv.writer(file)
        write.writerow([
            "timestamp_ms",
            "joint1_target",
            "joint2_target",
            "joint3_target"
        ])

        try:
            while True:
                line = ser.readline().decode().strip()
                values = line.split(",")
                if len(values) != 4:
                    continue
                try:
                    row = [int(value) for value in values]
                except ValueError:
                    continue

                write.writerow(row)
                print(row)

        except KeyboardInterrupt:
            print("Data collection finished.")
