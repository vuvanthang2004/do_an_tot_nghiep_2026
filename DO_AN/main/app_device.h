
#ifndef APP_DEVICE_H
#define APP_DEVICE_H

#include <stdbool.h>
#include "esp_err.h"

/* Khoi tao cac GPIO dieu khien thiet bi */
esp_err_t app_device_init(void);

/* Dieu khien cac thiet bi */
esp_err_t fan_set_state(bool on);

esp_err_t tec_set_state(bool on);

esp_err_t ion_set_state(bool on);

/* Dieu khien canh bao */
esp_err_t buzzer_set_state(bool on);

esp_err_t status_led_set_state(bool on);

#endif /* APP_DEVICE_H */
