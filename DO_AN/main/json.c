#include "json.h"
#include <stdlib.h>
#include "cJSON.h"
#include "sensor_data.h"

char *sensor_data_to_json(sensor_data_t *data)
{
    if (data == NULL) {
        return NULL;
    }
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return NULL;
    }
    if (cJSON_AddNumberToObject(root, "temperature", data-> temperature_c) == NULL ||
        cJSON_AddNumberToObject(root, "humidity", data-> humidity_pct) == NULL ||
        cJSON_AddNumberToObject(root, "mq2", data->mq2_raw) == NULL ||
        cJSON_AddNumberToObject(root, "pm25", data->dust_raw) == NULL ||
        cJSON_AddNumberToObject(root, "dht11_status", data->dht11_status) == NULL ||
        cJSON_AddNumberToObject(root, "mq2_status", data->mq2_status) == NULL ||                              
        cJSON_AddNumberToObject(root, "dust_status", data->dust_status) == NULL) {
        cJSON_Delete(root);
        return NULL;
    }

    /* Chuyen JSON object thanh chuoi JSON khong co khoang trang. */
    char *json_string = cJSON_PrintUnformatted(root);

    /* Chuoi da duoc tao rieng, nen co the xoa object goc. */
    cJSON_Delete(root);

    return json_string;
}
