#pragma once
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

typedef struct {
    spi_host_device_t host; // The SPI host used
    gpio_num_t cs_io;       // CS gpio number
    gpio_num_t miso_io;     // MISO gpio number
    bool intr_used;         // Whether to use polling or interrupt when waiting for write to be done.
} bmp280_config_t;