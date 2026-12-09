# Master–Follower Robot Arm

This project uses an STM32 NUCLEO-F446RE to build a master–follower robot arm. The first milestone is working: an AS5600 reads the angle of a rotating magnet, and an SSD1306 OLED displays the angle in degrees to one decimal place.

## Current hardware

| Device | STM32 peripheral | Signal pins | Address or ID |
| --- | --- | --- | --- |
| AS5600 magnetic angle sensor | I2C1, 100 kHz | PB6 (SCL), PB7 (SDA) | `0x36` (7-bit) |
| SSD1306 128×64 OLED | I2C2, 400 kHz | PB10 (SCL), PB3 (SDA) | `0x3C` (7-bit) |
| FEETECH STS3215 serial bus servo | USART1, half-duplex, 1 Mbps | PA9 (TX/RX) | `1` (ping target ID) |

Connect both modules to a common ground and ensure each I²C bus has pull-ups to 3.3 V. PB3 doubles as the SWO trace pin, so keep SWO disabled while using it for OLED SDA. The OLED address `0x3C` is passed to STM32 HAL as `0x78`.

USART2 provides debug output at 115200 baud, 8N1.

## Firmware and build

- [`as5600.c`](Core/Src/as5600.c) reads the sensor's 12-bit raw angle.
- [`ssd1306.c`](Core/Src/ssd1306.c) implements display initialization, framebuffer drawing, and a 5×7 digit font.
- [`main.c`](Core/Src/main.c) converts the raw angle to tenths of a degree, draws the value into the framebuffer, and sends it to the OLED.

Install CMake, Ninja, and the Arm GNU toolchain (`arm-none-eabi-gcc`). From the project root, run:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

Flash `build/Debug/AS5600_OLED.elf` through the Nucleo's ST-LINK. Rotate the magnet above the AS5600 and check that the angle changes on the display.

## STS3215 servo bring-up

The firmware configures USART1 for half-duplex communication at 1 Mbps and attempts to ping the FEETECH STS3215 servo at ID `1` on startup. The ping code in [`sts3215.c`](Core/Src/sts3215.c) builds the request, switches the UART to receive mode, and logs receive diagnostics to USART2.

**Verified:** The STM32 received a six-byte ping reply from servo ID `1` and printed `success` after validating the packet.

Next, read the servo's position and test a small unloaded move. Then map the AS5600 angle to a limited range of servo positions.
