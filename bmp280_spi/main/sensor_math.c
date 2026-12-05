#include "sensor_math.h"
#include <math.h>

static inline uint16_t u16_le(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static inline int16_t  s16_le(const uint8_t *p) { return (int16_t)u16_le(p); }

void bmp280_parse_calib(const uint8_t *b, bmp280_calib_t *c) {
    c->dig_T1 = u16_le(&b[0]);   // 0x88
    c->dig_T2 = s16_le(&b[2]);   // 0x8A
    c->dig_T3 = s16_le(&b[4]);   // 0x8C
    c->dig_P1 = u16_le(&b[6]);   // 0x8E
    c->dig_P2 = s16_le(&b[8]);   // 0x90
    c->dig_P3 = s16_le(&b[10]);  // 0x92
    c->dig_P4 = s16_le(&b[12]);  // 0x94
    c->dig_P5 = s16_le(&b[14]);  // 0x96
    c->dig_P6 = s16_le(&b[16]);  // 0x98
    c->dig_P7 = s16_le(&b[18]);  // 0x9A
    c->dig_P8 = s16_le(&b[20]);  // 0x9C
    c->dig_P9 = s16_le(&b[22]);  // 0x9E
}

//Provided by manufacturer 
calc_data temp_press_calc(int32_t raw_temp, int32_t raw_press,bmp280_calib_t c) {
    double var1 = (raw_temp/16384.0 - c.dig_T1/1024.0)*c.dig_T2;
    double var2 = pow((raw_temp/131072.0 - c.dig_T1/8192.0), 2) * c.dig_T3;
    int t_fine = var1+var2;
    double temperature = (var1 + var2) / 5120.0; 

    var1 = t_fine/2.0 - 64000.0;
    var2 = pow(var1,2) * c.dig_P6 / 32768.0;
    var2 = var2 + var1 * c.dig_P5 * 2.0;
    var2 = var2/4.0 + c.dig_P4 * 65536.0;
    var1 = (c.dig_P3 * pow(var1,2)/524288.0 + c.dig_P2 * var1) / 524288.0;
    var1 = (1.0 + var1/32768.0) * c.dig_P1;
    double p = 1048576.0 - raw_press;
    if (var1 == 0) {
        p = 0;
    }
    else {
        p = (p - var2/4096.0) * 6250.0 / var1;
    }
    var1 = c.dig_P9 * pow(p,2) / 2147483648.0;
    var2 = p * c.dig_P8 / 32768.0;
    
    p = p + (var1 + var2 + c.dig_P7) / 16.0;

    calc_data output;
    output.temperature = temperature;
    output.pressure = p;

    return output;
}