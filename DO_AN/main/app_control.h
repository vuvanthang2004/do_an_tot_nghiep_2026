
#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include <stdbool.h>
#include "esp_err.h"

/* Các chế độ hoạt động của hệ thống */
typedef enum {
    APP_MODE_AUTO,
    APP_MODE_MANUAL
} app_control_mode_t;

/* Khởi tạo module điều khiển */
esp_err_t app_control_init(void);

/* Điều khiển chế độ hoạt động */
esp_err_t app_control_set_mode(app_control_mode_t mode);
app_control_mode_t app_control_get_mode(void);

/* Điều khiển cảnh báo */
esp_err_t app_control_set_alarm(bool alarm);

/* Đọc trạng thái thiết bị */
bool app_control_get_fan_state(void);
bool app_control_get_tec_state(void);
bool app_control_get_ion_state(void);
bool app_control_get_buzzer_state(void);
bool app_control_get_status_led_state(void);

#endif /* APP_CONTROL_H */
