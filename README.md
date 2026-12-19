# Master–Follower Robot Arm

**One joint is working on hardware.** Turn the magnet on the master joint and the STS3215 servo follows the change in angle. An STM32 NUCLEO-F446RE reads the AS5600 sensor, commands the follower, and displays both measured angles on an OLED.

## How tracking works

At startup, the STM32 pings servo ID `1`, disables torque, and records each joint's position. It sets the servo goal to the servo's current position before enabling torque. Resetting the board establishes a new pair of reference positions.

Both devices use 4096 counts per revolution in single-turn operation. The controller applies the master's displacement to the follower's starting position at a 1:1 ratio.

```text
delta  = current master angle − startup master angle
target = startup servo position + delta
```

The controller corrects the delta when the master crosses 0°. For example, moving from 4090 to 6 counts adds 12 counts to the servo target. The two OLED readings can differ because each joint has its own starting angle.

**Travel limits.** The ±10° test limit is currently disabled. The loop sends targets from 1 through 4095 and skips targets outside that range, including zero. It does not enforce mechanical joint limits. Keep motion well within half a turn of the startup angle because crossing ±180° can reverse the calculated displacement abruptly.

## Hardware and wiring

| Device | STM32 peripheral | Signal pins | Address or ID |
| --- | --- | --- | --- |
| AS5600 magnetic angle sensor | I2C1, 100 kHz | PB6 (SCL), PB7 (SDA) | `0x36` (7-bit) |
| SSD1306 128×64 OLED | I2C2, 400 kHz | PB10 (SCL), PB3 (SDA) | `0x3C` (7-bit) |
| FEETECH STS3215 servo | USART1, half-duplex, 1 Mbps | PA9 (TX/RX) | `1` |

Use a suitable servo power supply and connect its ground to the STM32 and sensor grounds. Both I²C buses need pull-ups to 3.3 V. Keep SWO disabled because it shares PB3 with the OLED's SDA line. The firmware passes the OLED address to STM32 HAL as `0x78` (`0x3C << 1`).

## Build and test one joint

Install CMake, Ninja, and the Arm GNU toolchain (`arm-none-eabi-gcc`). Run these commands from the project root.

```sh
cmake --preset Debug
cmake --build --preset Debug
```

1. Secure the unloaded servo with room to move in both directions. Use single-turn position mode and enable write acknowledgments. The firmware can enable torque as soon as it starts.
2. Flash `build/Debug/AS5600_OLED.elf` through the Nucleo's ST-LINK.
3. Open USART2 at 115200 baud, 8N1. Hold both joints still and reset the board. Look for `Master Follower initialized` to confirm tracking started. The earlier `success` message confirms only the ping.
4. Turn the magnet a few degrees, then return it to its starting angle. The OLED shows the AS5600 angle on top and the measured servo position below, both in degrees to one decimal place. Compare how much each reading changes.

### Troubleshooting

- **Both readings update but the servo stays still.** Check the startup log. The display runs even if tracking initialization fails. Verify servo ID, baud rate, and write acknowledgments.
- **A reading disappears.** The display leaves that row blank when a read fails. A failed master read skips the current command. Tracking resumes on the next successful read.
- **`Servo command failed` appears.** The loop stops sending new targets until reset. Torque may remain enabled. Check power and UART wiring before restarting.

## Firmware guide

| File | Responsibility |
| --- | --- |
| [main.c](Core/Src/main.c) | Startup references, tracking, servo feedback, and OLED updates |
| [as5600.c](Core/Src/as5600.c) | Reads the 12-bit master angle over I²C |
| [sts3215.c](Core/Src/sts3215.c) | Pings the servo, reads and writes position and torque enable, and validates replies |
| [sts3215.h](Core/Inc/sts3215.h) | Servo register addresses and public driver functions |
| [ssd1306.c](Core/Src/ssd1306.c) | Draws digits into the framebuffer and updates the OLED |
