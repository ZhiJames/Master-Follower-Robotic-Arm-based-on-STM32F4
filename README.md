# Master–Follower Robot Arm

**The TCA9548A I²C multiplexer is working on hardware.** The STM32 NUCLEO-F446RE scans channels 0, 1, and 2 one at a time. This lets each AS5600 angle sensor use the same address (`0x36`) without responding to another sensor’s read.

The firmware records an angle and a validity flag for each channel. The tracking code still controls one STS3215 servo (ID `1`). The OLED shows one sensor reading and the measured servo position.

**Tracking integration is in progress.** Mux initialization disables all channels. The startup code attempts to read the master angle before selecting a channel, so a sensor behind the mux is unreachable during that read. The scan can still run with tracking disabled. After a successful scan, the separate OLED and tracking read uses the last selected channel (CH2).

## How tracking works

When initialization succeeds, the STM32 stores the master angle, sets the servo goal to zero if needed, and enables torque. The servo can move to zero at startup. Both devices use 4096 counts per revolution.

```text
delta  = current master angle − startup master angle
target = delta  (servo reference = 0)
```

The controller corrects the delta when the master crosses 0°. For example, moving from 4090 to 6 counts adds 12 counts to the servo target. The two OLED readings can differ because each joint has its own starting angle.

**Travel limits.** The ±10° test limit is currently disabled. The loop sends targets from 0 through 4095 and skips targets outside that range. It does not enforce mechanical joint limits. Keep motion well within half a turn of the startup angle because crossing ±180° can reverse the calculated displacement abruptly.

## Hardware and wiring

| Device | STM32 peripheral | Signal pins | Address or ID |
| --- | --- | --- | --- |
| TCA9548A I²C multiplexer | I2C1, 100 kHz | PB6 (SCL), PB7 (SDA) | `0x70` (7-bit) |
| AS5600 magnetic angle sensors | I2C1 via TCA9548A | SD0/SC0, SD1/SC1, SD2/SC2 | `0x36` (7-bit) |
| SSD1306 128×64 OLED | I2C2, 400 kHz | PB10 (SCL), PB3 (SDA) | `0x3C` (7-bit) |
| FEETECH STS3215 servo | USART1, half-duplex, 1 Mbps | PA9 (TX/RX) | `1` |

Use a suitable servo power supply and connect its ground to the STM32 and sensor grounds. Both I²C buses need pull-ups to 3.3 V. Keep SWO disabled because it shares PB3 with the OLED's SDA line. The firmware passes the OLED address to STM32 HAL as `0x78` (`0x3C << 1`).

## Build and test the mux

Install CMake, Ninja, and the Arm GNU toolchain (`arm-none-eabi-gcc`). Run these commands from the project root.

```sh
cmake --preset Debug
cmake --build --preset Debug
```

1. Secure the unloaded servo with room to move in both directions. Use single-turn position mode and enable write acknowledgments. The firmware can enable torque as soon as it starts.
2. Flash `build/Debug/AS5600_OLED.elf` through the Nucleo's ST-LINK.
3. Open USART2 at 115200 baud, 8N1. Hold both joints still and reset the board. With all sensors behind the mux, expect tracking initialization to fail as described above. The earlier `success` message confirms only the ping.
4. In a debugger, inspect `valid` and `joint_angle` just after the channel scan in `main.c`. Rotate one magnet at a time. Check that the matching channel has `valid[i] == 1` and its angle changes in degrees. Ignore stored angles where the flag is zero.

### Troubleshooting

- **Both readings update but the servo stays still.** Check the startup log. The display runs even if tracking initialization fails. Verify servo ID, baud rate, and write acknowledgments.
- **A reading disappears.** The display leaves that row blank when a read fails. A failed master read skips the current command. Tracking resumes on the next successful read.
- **`Servo command failed` appears.** The loop stops sending new targets until reset. Torque may remain enabled. Check power and UART wiring before restarting.

## Robot Arm State Machine

The robot arm uses a finite state machine (FSM) to manage operating modes and fault handling.

| State | Description|
|-------|------------|
| IDLE  | Monitors servo feedback and awaits commands |
| TRACKING | Follows master joint movements |
| TRAJECTORY | Executes software-generated trajectories |
| FAULT | Handles detected hardware and motion errors |

[View FSM Diagram](docs/Robot_Arm_FSM.pdf)

## Firmware guide

| File | Responsibility |
| --- | --- |
| [main.c](Core/Src/main.c) | Startup references, tracking, servo feedback, and OLED updates |
| [tca9548a.c](Core/Src/tca9548a.c) | Initializes the mux, selects a channel, reads the channel mask, and disables all channels |
| [as5600.c](Core/Src/as5600.c) | Reads the 12-bit master angle over I²C |
| [sts3215.c](Core/Src/sts3215.c) | Pings the servo, reads and writes position and torque enable, and validates replies |
| [sts3215.h](Core/Inc/sts3215.h) | Servo register addresses and public driver functions |
| [ssd1306.c](Core/Src/ssd1306.c) | Draws digits into the framebuffer and updates the OLED |
