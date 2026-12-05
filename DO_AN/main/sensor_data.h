#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#include "esp_err.h"

/* Cấu trúc lưu trữ dữ liệu cảm biến */
typedef struct {
    float temperature_c;
    float humidity_pct;
    int mq2_raw;
    int dust_raw;

    esp_err_t dht11_status;
    esp_err_t mq2_status;
    esp_err_t dust_status;

} sensor_data_t;

/* Khai báo hàm đọc dữ liệu từ các cảm biến */
esp_err_t sensor_data_read(sensor_data_t *data);

#endif /* SENSOR_DATA_H */