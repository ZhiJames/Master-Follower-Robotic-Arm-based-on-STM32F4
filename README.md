# Master–Follower Robot Arm

An STM32 NUCLEO-F446RE project for a three-joint robot arm. Each joint pairs an AS5600 magnetic angle sensor on the master arm with an STS3215 servo on the follower. The design supports two motion modes, manual tracking and software-generated trajectories.

**Current progress:** The firmware checks all three servos at startup and monitors their positions in idle. Tracking calculations and sinusoidal trajectory generation are implemented, but the main loop does not yet send targets from either mode.

> [!WARNING]
> A separate startup test in [main.c](Core/Src/main.c) can disable torque on servo 1, command position 0, and re-enable torque even if arm initialization failed. Support the arm and keep its travel clear before powering it. The current fault state does not actively stop the servos.

## Finite state machine

The diagram shows the intended transitions. The table describes what the firmware currently does.

![Robot arm state machine showing idle, tracking, trajectory and fault transitions](docs/Robot_Arm_FSM.svg)

| Serial state | State | Current behavior |
| --- | --- | --- |
| 0 | `ARM_IDLE` | Reads all three servo positions each cycle. Any failed read enters `ARM_FAULT`. |
| 1 | `ARM_TRACKING` | Reserved for master–follower control. The handler is empty. |
| 2 | `ARM_TRAJECTORY` | Updates all three joint targets and enters `ARM_FAULT` if a target fails validation. |
| 3 | `ARM_FAULT` | Stops polling positions. Recovery requires a restart. |

After the multiplexer initializes, `RobotArm_Init()` pings the configured servo IDs and reads their positions. Successful checks select idle. A failed ping or position read selects fault.

## Motion algorithms

### Master–follower tracking

[RobotArm_ReadSensors()](App/Src/robot_arm.c) selects one TCA9548A channel at a time so three AS5600 sensors can share address `0x36`. It stores each raw angle and its validity flag. The idle loop currently polls only the servos.

[Tracking_CalculateTarget()](App/Src/tracking.c) computes a relative target in encoder counts, with 4096 counts per revolution.

```text
delta  = current master angle − initial master angle
target = initial servo position + wrap_corrected(delta)
```

For example, a master moving from 4090 to 6 advances by 12 counts. A follower starting at 2048 would receive a target of 2060. The function rejects targets outside 0–4095. Mechanical joint limits still need to be configured and enforced.

### Sinusoidal trajectories

Each [joint](App/Inc/robot_arm.h) has its own `Trajectory_t`. The [trajectory module](App/Src/trajectory.c) computes a floating-point position from elapsed time.

```text
position(t) = center + amplitude × sin(2π × frequency × t + phase)
```

Center and amplitude are in encoder counts, frequency in Hz, and phase in radians. `Trajectory_Start()` records the start time in milliseconds. `Trajectory_Sine()` converts elapsed time to seconds for the equation.

`Trajectory_Valid()` checks that the parameters are finite, frequency is positive, and the entire sine wave fits within the supplied position limits. For example, a center of 2048 and amplitude of 200 produce targets from 1848 to 2248.

![Three sinusoidal joint targets in encoder counts over 10 seconds](docs/trajectory.svg)

The plot shows software-generated targets recorded over UART. Measuring how closely the servos follow these targets requires a separate position feedback recording.

## Hardware and wiring

| Device | STM32 peripheral | Signal pins | Address or ID |
| --- | --- | --- | --- |
| TCA9548A I²C multiplexer | I2C1, 100 kHz | PB6 (SCL), PB7 (SDA) | `0x70` (7-bit) |
| AS5600 magnetic angle sensors | I2C1 via TCA9548A | SD0/SC0, SD1/SC1, SD2/SC2 | `0x36` (7-bit) |
| SSD1306 128×64 OLED | I2C2, 400 kHz | PB10 (SCL), PB3 (SDA) | `0x3C` (7-bit) |
| FEETECH STS3215 servos | USART1, half-duplex, 1 Mbps | PA9 (TX/RX) | `1`, `2`, `3` |

Use a suitable servo power supply and connect its ground to the STM32 and sensor grounds. Both I²C buses need pull-ups to 3.3 V. Keep SWO disabled because it shares PB3 with the OLED's SDA line. The firmware passes the OLED address to STM32 HAL as `0x78` (`0x3C << 1`).

The joint configuration in [main.c](Core/Src/main.c) maps CH0 → servo 1, CH1 → servo 2, and CH2 → servo 3. All three home positions are set to 2048 counts. Startup does not run a homing sequence.

## Build and check servo feedback

Install CMake, Ninja, and the Arm GNU toolchain (`arm-none-eabi-gcc`). From the project root, run

```sh
cmake --preset Debug
cmake --build --preset Debug
```

1. Review the startup warning above. Connect the three servos with unique IDs 1–3.
2. Flash `build/Debug/AS5600_OLED.elf` through the Nucleo's ST-LINK.
3. Open USART2 at **115200 baud, 8N1**. The firmware prints the state and servo feedback roughly every 500 ms. The OLED displays a startup test pattern.

Example idle output with illustrative positions

```text
State: 0
Servo 1 | Position: 2048 | Valid: 1
Servo 2 | Position: 2012 | Valid: 1
Servo 3 | Position: 2100 | Valid: 1
```

### Troubleshooting

- **State 3** — Check servo power, common ground, IDs and the 1 Mbps half-duplex connection. In fault, the log repeats stored readings. A position with `Valid: 0` may be stale.
- **`Initalization Falied` after the arm status** — This message comes from the separate servo 1 test. It attempts to read the AS5600 without selecting a mux channel first. Check the numeric state to determine whether the three-servo initialization succeeded.

## Firmware guide

| Source | Responsibility |
| --- | --- |
| [main.c](Core/Src/main.c) | Joint configuration, startup tests, main loop and serial logging |
| [peripheral_init.c](Core/Src/peripheral_init.c) | STM32 I²C and UART configuration |
| [robot_arm.h](App/Inc/robot_arm.h) and [robot_arm.c](App/Src/robot_arm.c) | Joint data, arm initialization, feedback and state transitions |
| [tracking.c](App/Src/tracking.c) and [trajectory.c](App/Src/trajectory.c) | Relative tracking targets and sinusoidal position generation |
| [tca9548a.c](Components/TCA9548A/tca9548a.c) and [as5600.c](Components/AS5600/as5600.c) | Channel selection and magnetic angle readings |
| [sts3215.c](Components/STS3215/sts3215.c) | Servo communication, position and torque commands |
| [ssd1306.c](Components/SSD1306/ssd1306.c) | OLED framebuffer and display updates |
