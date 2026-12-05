#ifndef SENSOR_MATH_H
#define SENSOR_MATH_H

#include <stdio.h>
#include <stdint.h>


typedef struct {
    uint16_t dig_T1;  int16_t dig_T2;  int16_t dig_T3;
    uint16_t dig_P1;  int16_t dig_P2;  int16_t dig_P3;
    int16_t  dig_P4;  int16_t dig_P5;  int16_t dig_P6;
    int16_t  dig_P7;  int16_t dig_P8;  int16_t dig_P9;
} bmp280_calib_t;

typedef struct {
    float temperature;
    float pressure;
} calc_data;

// b points to the 24 calibration bytes (register 0x88 first), i.e. rx_buffer + 1
void bmp280_parse_calib(const uint8_t *b, bmp280_calib_t *c);

calc_data temp_press_calc(int32_t raw_temp, int32_t raw_pressure, bmp280_calib_t c);

#endif