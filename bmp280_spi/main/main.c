#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h" 

#include "sensor_math.h"

static const char *TAG = "BMP280_DRIVER";

#define BMP280_CALIB_LEN        24
#define BMP280_TEMP_PRESS_LEN  6

#define SPI_MISO_IO     19
#define SPI_MOSI_IO     23
#define SPI_CLK_IO      18
#define SPI_CS_IO       5
#define BMP280_HOST     SPI3_HOST

#define BMP280_ID_REG_ADDR                  0xD0
#define BMP280_CALIBRATION_REG_ADDR_START   0x88 //The first of the 24 readable calibration registers, the BMP will auto increment when being read. 
#define BMP280_TEMP_PRESS_REG_ADDR_START    0xF7
#define BMP280_CTRL_MEAS_REG_ARR            0xF4


void addr_check(spi_device_handle_t spi) {
    spi_transaction_t trans = {
        .length = 16,
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        .tx_data[0] = BMP280_ID_REG_ADDR | 0x80,
        .tx_data[1] = 0x00
    };

    esp_err_t ret = spi_device_transmit(spi, &trans);
    if (ret == ESP_OK) {
        if (trans.rx_data[1] != 0x58) {  // rx_data[0] is garbage, rx_data[1] holds the sensor's reply
            {ESP_LOGE(TAG, "Wrong sensor address! ID register (0xD0) returned: 0x%02X, expecting 0x58",trans.rx_data[1]); exit(1);}
        }    
        else {
            ESP_LOGI(TAG, "Success! ID register (0xD0) returned: 0x%02X", trans.rx_data[1]);
        }
    }
    else {
        ESP_LOGE(TAG, "SPI communication failed: %s", esp_err_to_name(ret));    
        exit(1);
    }
}

esp_err_t calibration_read(spi_device_handle_t spi, uint8_t *rx_buffer) {
    uint8_t tx_buffer[BMP280_CALIB_LEN+1] = {0};
    tx_buffer[0] = BMP280_CALIBRATION_REG_ADDR_START | 0x80;

    spi_transaction_t trans = {
        .length = (BMP280_CALIB_LEN+1)*8,
        .rxlength = 0,
        .tx_buffer = tx_buffer,
        .rx_buffer = rx_buffer,
    };
    
    return spi_device_polling_transmit(spi, &trans);
}

void wake_up(spi_device_handle_t spi) {
    spi_transaction_t trans = {
    .length = 16,
    .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
    .tx_data[0] = BMP280_CTRL_MEAS_REG_ARR & 0x7F,
    .tx_data[1] = 0x27
    };

    esp_err_t ret = spi_device_transmit(spi, &trans);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Device woken and configured");
    }
    else {
        ESP_LOGE(TAG, "SPI communication failed: %s", esp_err_to_name(ret));    
        exit(1);
    }
}

esp_err_t temp_press_read(spi_device_handle_t spi, uint8_t *rx_buffer) {
    uint8_t tx_buffer[BMP280_TEMP_PRESS_LEN+1] = {0};
    tx_buffer[0] = BMP280_TEMP_PRESS_REG_ADDR_START | 0x80;

    spi_transaction_t trans = {
        .length = (BMP280_TEMP_PRESS_LEN+1)*8,
        .rxlength = 0,
        .tx_buffer = tx_buffer,
        .rx_buffer = rx_buffer,
    };
    
    return spi_device_polling_transmit(spi, &trans);
}

static bool calib_looks_valid(const bmp280_calib_t *c) {
    return c->dig_T1 != 0 && c->dig_T1 != 0xFFFF &&
           c->dig_P1 != 0 && c->dig_P1 != 0xFFFF;
}

static esp_err_t bmp280_load_calib(spi_device_handle_t dev, bmp280_calib_t *calib) {
    uint8_t rx[BMP280_CALIB_LEN + 1];
    for (int attempt = 1; attempt <= 3; attempt++) {
        if (calibration_read(dev, rx) == ESP_OK) {
            bmp280_parse_calib(rx + 1, calib);
            if (calib_looks_valid(calib)) return ESP_OK;
            ESP_LOGW(TAG, "Calibration looks invalid (attempt %d)", attempt);
        } else {
            ESP_LOGW(TAG, "Calibration read failed (attempt %d)", attempt);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return ESP_FAIL;
}

void app_main(void)
{   
    int N = 100;

    spi_bus_config_t buscfg = {
    .miso_io_num = SPI_MISO_IO,
    .mosi_io_num = SPI_MOSI_IO,
    .sclk_io_num = SPI_CLK_IO,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = 32,
    };

    ESP_ERROR_CHECK(spi_bus_initialize(BMP280_HOST, &buscfg, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1 * 1000 * 1000, // 1 MHz clock
        .mode = 0,                         // SPI mode 0 (CPOL=0, CPHA=0)
        .spics_io_num = SPI_CS_IO,        // CS pin (automatically toggled by driver)
        .queue_size = 1,
    };

    spi_device_handle_t dev_handle;

    ESP_ERROR_CHECK(spi_bus_add_device(BMP280_HOST, &devcfg, &dev_handle));

    addr_check(dev_handle);
    wake_up(dev_handle);
    vTaskDelay(pdMS_TO_TICKS(10));

    uint8_t cal_rx_data[BMP280_CALIB_LEN + 1];
    bmp280_calib_t calib;

    
    esp_err_t ret = calibration_read(dev_handle, cal_rx_data);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Calibration data read");
    } else {
        ESP_LOGE(TAG, "SPI burst read failed: %s", esp_err_to_name(ret));
    }


  /*  
    if (bmp280_load_calib(dev_handle, &calib) != ESP_OK) {
    ESP_LOGE(TAG, "BMP280 calibration unavailable, sensor disabled");
    while (1) vTaskDelay(pdMS_TO_TICKS(1000));   // fault state: stop measuring, stay alive
    }
    */
  // Fault state: stop measuring, stay alive


    bmp280_parse_calib(cal_rx_data + 1, &calib);

    while (1) {
        /*        
        uint8_t tprd[BMP280_TEMP_PRESS_LEN + 1]; //stands for temp_press_rx_data

        esp_err_t ret = temp_press_read(dev_handle, tprd);
        if (ret == ESP_OK) {
            int32_t raw_press = (tprd[1]<<12) | (tprd[2]<<4) | (tprd[3]>>4);
            int32_t raw_tempt = (tprd[4]<<12) | (tprd[5]<<4) | (tprd[6]>>4);

            calc_data calculated_data = temp_press_calc(raw_tempt, raw_press, calib);

            ESP_LOGI(TAG, "Raw Press: %02X", raw_press);
            ESP_LOGI(TAG, "Calculated Temperature: %0.2f; Calculated Pressure: %0.2f", calculated_data.temperature, calculated_data.pressure);  
        } else {
            ESP_LOGE(TAG, "SPI burst read failed: %s", esp_err_to_name(ret));
        }


        vTaskDelay(pdMS_TO_TICKS(1000));
        */
        double st = 0, sp = 0;
        for (int i=0; i<N; i++) {
            uint8_t tprd[BMP280_TEMP_PRESS_LEN + 1]; //stands for temp_press_rx_data

            esp_err_t ret = temp_press_read(dev_handle, tprd);
            if (ret == ESP_OK) {
            int32_t raw_press = (tprd[1]<<12) | (tprd[2]<<4) | (tprd[3]>>4);
            int32_t raw_tempt = (tprd[4]<<12) | (tprd[5]<<4) | (tprd[6]>>4);

            calc_data calculated_data = temp_press_calc(raw_tempt, raw_press, calib);
            st+=calculated_data.temperature;
            sp+=calculated_data.pressure;
            }
            else {
            ESP_LOGE(TAG, "SPI burst read failed: %s", esp_err_to_name(ret));
            }
        }
            ESP_LOGI(TAG, "DRIVER: T = %0.2f; P = %0.2f", st/N, sp/N);  

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

