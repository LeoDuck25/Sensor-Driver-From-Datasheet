# BMP280 Driver From the Datasheet (ESP32, ESP-IDF, C)

---

## Features

- **Device bring-up:** `ID` register check (`0xD0`, expects `0x58`), normal-mode wake-up and oversampling configuration (`ctrl_meas` `0xF4` = `0x27`: 1x temp, 1x pressure, Normal mode)
- **Calibration burst read:** single SPI transaction reads all 24 factory trimming registers (`0x88`–`0x9F`) at startup
- **Measurement burst read:** single SPI transaction reads raw pressure and temperature (`0xF7`–`0xFC`, 6 bytes) so both values come from the same measurement cycle
- **20-bit unpacking & compensation:** reconstructs 20-bit raw ADC values and applies the Bosch datasheet compensation formulas using the device's calibration coefficients
- **Host-side unit tests:** calibration parsing and compensation math tested on PC against known datasheet vectors
- **CI:** GitHub Actions builds and runs the tests on every push

## Architecture
```
main/
├── main.c          # ESP-IDF: SPI3 bus setup, device init, burst reads, averaging loop
├── sensor_math.c   # Pure C: calibration parsing + Bosch compensation math (no hardware deps)
└── sensor_math.h
tests/
└── test.c   # Host-side unit tests (gcc)
Makefile                 # make test
.github/workflows/       # CI
```
Hardware stays in `main.c`; Math stays in `sensor_math.c` so it can be verified without a board.

## Hardware

| Signal | ESP32 pin | BMP280 |
|--------|-----------|--------|
| MISO   | GPIO 19   | SDO    |
| MOSI   | GPIO 23   | SDI    |
| SCLK   | GPIO 18   | SCK    |
| CS     | GPIO 5    | CSB    |
| 3V3    | 3V3       | VCC    |
| GND    | GND       | GND    |

- SPI (`SPI3_HOST`) @ 1 MHz, Mode 0 (`CPOL=0`, `CPHA=0`)
- CS managed automatically by the ESP-IDF SPI master driver

## Build & Run

**Firmware** (ESP-IDF v5.x):
```bash
idf.py set-target esp32
idf.py build flash monitor
```

**Unit tests** (any machine with gcc):
```bash
make test
```
## How It Works

SPI register access uses bit 7 of the address byte to select the operation (1 = read via | 0x80, 0 = write via & 0x7F):

CSB  : HIGH ──┐                                                        ┌── HIGH
MOSI :        │ reg_addr | 0x80 |  0x00  |  0x00  |  ...  |   0x00     │
MISO :        │    (garbage)    | byte 0 | byte 1 |  ...  |  byte N-1  │

- **Full-duplex offset**: rx_buffer[0] is clocked in while the master transmits the register address, so valid sensor data starts at rx_buffer[1].

- **Auto-increment**: holding CSB low while clocking out dummy bytes (0x00) reads consecutive registers in one transaction (24 bytes for calibration, 6 bytes for pressure + temperature).

**Decoding:** pressure and temperature are each stored across 3 registers as 20-bit values (MSB, LSB, and the upper 4 bits of XLSB).

int32_t raw_press = (tprd[1] << 12) | (tprd[2] << 4) | (tprd[3] >> 4);
int32_t raw_temp  = (tprd[4] << 12) | (tprd[5] << 4) | (tprd[6] >> 4);

**Annotated Pulseview Capture**
Readings during address check, oversampling configuration:
![Address Check](images/address_check.png)
![Oversampling Config](images/oversampling.png)

Readings during cailbration data burst read:
![Calibration](images/calibation.png)
Readings during sensor data burst read:
![Burst read](images/data_read.png)

## Verification

| Check | Method | Status |
|-------|--------|--------|
| Conversion math | Host unit tests (known vectors, edge cases) | ✅ Passing in CI |
| Bus transactions | Logic analyzer capture, decoded and annotated against the code | ✅ Verified |
| Reference agreement | Mean of 100 samples per pose vs. reference library, same config | ✅ Verified |

## Results

| Parameter | Driver | Reference | Δ |
|------|----------------------|-------------------------|--------|
| Temperature (°C)| 26.23 | 26.12 | 0.11    |
| Pressure (Pa)| 101,203.7 | 101,200.1 | 3.6 |

## Roadmap

    [x] SPI bus + device init, ID check

    [x] Calibration & measurement burst reads + 20-bit decoding

    [x] Compensation math + host unit tests + CI

    [x] Annotated logic analyzer capture

    [x] Reference-library comparison (100-sample average)

    [ ] Structured error handling (retry calibration load, fault state instead of abort)

## References

    Bosch Sensortec BMP280 Datasheet

    ESP-IDF SPI Master Driver documentation