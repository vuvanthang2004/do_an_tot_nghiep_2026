
#ifndef APP_MQTT_H
#define APP_MQTT_H

#include <stdbool.h>
#include "esp_err.h"

/*
 * Callback nhan du lieu MQTT tu Backend.
 * topic: ten topic nhan duoc.
 * payload: noi dung message.
 */
typedef void (*app_mqtt_message_cb_t)(
    const char *topic,
    const char *payload
);

/* Khoi tao MQTT client */
esp_err_t app_mqtt_init(void);

/* Dang ky ham callback nhan message */
void app_mqtt_register_message_callback(
    app_mqtt_message_cb_t callback
);

/* Kiem tra trang thai ket noi MQTT */
bool app_mqtt_is_connected(void);

/* Gui du lieu cam bien len Backend */
esp_err_t app_mqtt_publish_sensor_json(const char *json);

/* Gui trang thai thiet bi len Backend */
esp_err_t app_mqtt_publish_device_status(const char *json);

#endif /* APP_MQTT_H */
