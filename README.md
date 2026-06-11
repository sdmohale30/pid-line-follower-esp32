# PID Line Follower Robot — ESP32

![Demo](docs/demo.gif)

![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Language](https://img.shields.io/badge/Language-C%2B%2B%20Arduino-orange)
![Control](https://img.shields.io/badge/Control-PID-green)
![Interface](https://img.shields.io/badge/Tuning-Bluetooth-purple)

## Overview
A PID-controlled line follower robot built on an ESP32.
An 8-sensor IR array provides the line position, which feeds
a discrete-time PID controller that steers two DC motors
via an H-bridge driver. Kp, Ki, and Kd can be tuned live
over Bluetooth without recompiling or reflashing.

## How it works

### Sensor position calculation
8 IR sensors are read via ADC. A weighted average gives
a single position value from 0 (far left) to 7000 (far right).
The centre target is 3500.

```
position = Σ(sensor_value[i] × i × 1000) / Σ(sensor_value[i])
error    = position − 3500
```

### PID control loop
```
correction = Kp×error + Ki×Σerror + Kd×(error − prev_error)
left_speed  = baseSpeed + correction
right_speed = baseSpeed − correction
```

### Bluetooth tuning interface
Connect to **LFR_Tuning** via any Bluetooth serial app.
Send commands in the format `P25.5`, `I0.1`, `D15.0`.

| Command | Example  | Effect                        |
|---------|----------|-------------------------------|
| `Pxx`   | `P25.5`  | Set Kp to 25.5                |
| `Ixx`   | `I0.1`   | Set Ki to 0.1 (resets integral) |
| `Dxx`   | `D15.0`  | Set Kd to 15.0                |

## Hardware

| Component          | Quantity | Notes                        |
|--------------------|----------|------------------------------|
| ESP32 DevKit V1    | 1        | Main controller              |
| IR sensor array    | 1        | 8 sensors, analog output     |
| TB6612FNG / L298N  | 1        | H-bridge motor driver        |
| DC gear motors     | 2        | With wheels                  |
| LiPo battery       | 1        | 7.4V 2S recommended          |
| Chassis            | 1        | Any 2WD robot chassis        |

## Pin connections

| Signal  | ESP32 GPIO | Notes             |
|---------|------------|-------------------|
| AIN1    | 18         | Left motor dir    |
| AIN2    | 19         | Left motor dir    |
| PWMA    | 23         | Left motor speed  |
| BIN1    | 5          | Right motor dir   |
| BIN2    | 17         | Right motor dir   |
| PWMB    | 22         | Right motor speed |
| STBY    | 21         | Driver standby    |
| Sensor 0| 34         | Leftmost sensor   |
| Sensor 1| 35         |                   |
| Sensor 2| 32         |                   |
| Sensor 3| 33         |                   |
| Sensor 4| 25         |                   |
| Sensor 5| 26         |                   |
| Sensor 6| 27         |                   |
| Sensor 7| 14         | Rightmost sensor  |

## Circuit
![Circuit diagram](docs/circuit.png)

## Tuned values (final)
| Parameter | Value | Notes                             |
|-----------|-------|-----------------------------------|
| Kp        | 25    | Proportional — main steering gain |
| Ki        | 0     | Integral — disabled (fast track)  |
| Kd        | 15    | Derivative — prevents oscillation |
| Base speed| 150   | PWM duty cycle (0-255)            |

See [docs/pid_tuning.md](docs/pid_tuning.md) for full tuning log.

## Known issues and improvements
- Integral is reset on every Bluetooth command — prevents
  windup but loses accumulated correction on gain changes
- GPIO 34/35 are input-only on ESP32 — cannot use OUTPUT
  mode on these pins (correct as used here)
- Future: add EEPROM save/load for PID gains so tuning
  persists across power cycles

## What I learned
- Weighted centroid algorithm for multi-sensor position estimation
- Why Ki=0 is often correct for fast line followers —
  the integral accumulates during tight turns and causes overshoot
- LEDC peripheral on ESP32 replaces analogWrite() for PWM
- Bluetooth serial as a wireless debug/tuning interface
  eliminates reflashing during tuning sessions
