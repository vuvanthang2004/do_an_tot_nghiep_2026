#include "sensor_data.h"
#include "mq_2.h"
#include"cJSON.h"
#include<stdlib.h>
#include"dht11.h"
#include "Sharp_GP2Y1010AU0F.h"
#include <stddef.h>

typedef struct {
    float temperature_c;
    float humidity_pct;
    int mq2_raw;
    int dust_raw;
    esp_err_t dht11_status;
    esp_err_t mq2_status;
    esp_err_t dust_status;

} sensor_data_t;

esp_err_t sensor_data_read(sensor_data_t *data)
{
    if( data == NULL) return ESP_ERR_INVALID_ARG;
    *data = (sensor_data_t){0};
    dht11_data_t dht_data = {0};
    esp_err_t ret = dht11_read(&dht_data);
    data->dht11_status = ret;
    if(ret == ESP_OK){
        data-> temperature_c =dht_data.temperature_c;
        data-> humidity_pct = dht_data.humidity_pct;
    }
    else return ret;
    int mq_2=0;
    esp_err_t check =mq2_read_raw(&mq_2);
    if(check==ESP_OK){
        data->mq2_raw= mq_2;
        data->mq2_status= check;
    }
    else return check;

    int sharp=0;
    esp_err_t check_sharp = sharp_gp2y1010_read_raw(&sharp);
    if(check_sharp == ESP_OK){
        data-> dust_raw= sharp;
        data-> dust_status = check_sharp;
    }
    else return check_sharp;

    return ESP_OK;
}

