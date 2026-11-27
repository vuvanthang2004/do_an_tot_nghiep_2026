
#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#include "esp_err.h"
#include "dht11.h"

/* Cau truc tong hop du lieu tu 3 cam bien */
typedef struct {
    float temperature_c;
    float humidity_pct;

    int mq2_raw;
    int dust_raw;

    esp_err_t dht11_status;
    esp_err_t mq2_status;
    esp_err_t dust_status;

} sensor_data_t;

/* Khoi tao ca 3 cam bien */
esp_err_t sensor_data_init(void);

/* Doc va tong hop du lieu tu cac cam bien */
esp_err_t sensor_data_read(sensor_data_t *data);

#endif /* SENSOR_DATA_H */
