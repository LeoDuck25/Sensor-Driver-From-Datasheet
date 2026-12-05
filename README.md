# Sensor Data From the Datasheet (ESP32, ESP-IDF, C)

[![host-tests](https://github.com/LeoDuck25/Sensor-Driver-From-Datasheet/actions/workflows/tests.yml/badge.svg)](https://github.com/LeoDuck25/Sensor-Driver-From-Datasheet/actions/workflows/tests.yml)

Bare-metal-style I2C and SPI drivers for the InvenSense MPU-6050 IMU and the BMP280, written against the register map with **no vendor or Arduino libraries**. Raw-to-physical conversion lives in a hardware-independent C module that is unit-tested on a PC and in CI.

## I2C Driver
To folder: [I2C Driver](mpu6050_i2c/)

### Overview
The following are covered by the project: 
- **Identity check**
- **Burst read**
- **Unit converstion**
- **Host-side unit test**
- **CI**

### Key Results

| Pose | Driver (g) X / Y / Z | Reference (g) X / Y / Z | Δ (mg) | \|a\| (g) |
|------|----------------------|-------------------------|--------|-----------|
| +Z up |0.0139/-0.0127/0.9992| | |0.9994|
| −Z up |0.0802/0.0272/-0.9962| | |0.9998|
| +X up | | | | |
| −X up |-0.9982/0.0204/-0.0371| | |0.9991|
| +Y up |-0.0315/0.9935/-0.1112 | | |1.0002|
| −Y up |-0.0199/-1.0007/-0.0163| | |1.0010|

## SPI Driver
To folder: [SPI Driver](bmp280_spi/)

### Overview
The following content are covered by the project:
- **Identity check**
- **Burst read**
- **Calibration**
- **Unit converstion**
- **Host-side unit test**
- **CI**

### Key Results

| Parameter | Driver | Reference | Δ |
|------|----------------------|-------------------------|--------|
| Temperature (°C)| 26.23 | 26.12 | 0.11    |
| Pressure (Pa)| 101,203.7 | 101,200.1 | 3.6 |
