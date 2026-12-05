#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../main/sensor_math.h"

static void test_bmp280_parse_calib(void) {
    uint8_t b[24] = {0};
    b[0] = 0x70; b[1] = 0x6B;   // dig_T1 = 0x6B70 = 27504 (unsigned)
    b[4] = 0x18; b[5] = 0xFC;   // dig_T3 = 0xFC18 = -1000 (signed)
    b[22] = 0x70; b[23] = 0x17; // dig_P9 = 0x1770 = 6000 (last field)

    bmp280_calib_t c;
    bmp280_parse_calib(b, &c);
    assert(c.dig_T1 == 27504);
    assert(c.dig_T3 == -1000);
    assert(c.dig_P9 == 6000);

    printf("parse calib test passed\n");
}

static int close_d(double a, double b, double tol) { return fabs(a - b) < tol; }

static void test_bmp280_temp_press_calc(void) {
    bmp280_calib_t c = {
        .dig_T1 = 27504, .dig_T2 = 26435, .dig_T3 = -1000,
        .dig_P1 = 36477, .dig_P2 = -10685, .dig_P3 = 3024,
        .dig_P4 = 2855,  .dig_P5 = 140,    .dig_P6 = -7,
        .dig_P7 = 15500, .dig_P8 = -14600, .dig_P9 = 6000,
    };
    calc_data r = temp_press_calc(519888, 415148, c);
    assert(close_d(r.temperature, 25.08, 0.01));
    assert(close_d(r.pressure, 100653.27, 1.0));
    printf("temp/press calc test passed\n");
}

int main(void){
    test_bmp280_parse_calib();
    test_bmp280_temp_press_calc();
    return 0;
}