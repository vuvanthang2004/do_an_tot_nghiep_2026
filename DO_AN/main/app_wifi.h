
#ifndef APP_WIFI_H
#define APP_WIFI_H

#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

/* Khoi tao va bat dau ket noi Wi-Fi */
esp_err_t app_wifi_init(void);

/* Cho den khi Wi-Fi ket noi thanh cong */
esp_err_t app_wifi_wait_connected(TickType_t timeout_ticks);

/* Kiem tra trang thai ket noi Wi-Fi */
bool app_wifi_is_connected(void);

#endif /* APP_WIFI_H */
