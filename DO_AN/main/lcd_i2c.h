#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

// Cấu trúc quản lý LCD
typedef struct {
    i2c_master_dev_handle_t dev;
    uint8_t backlight;
} lcd_i2c_t;

// Khởi tạo LCD
esp_err_t lcd_i2c_init(
    lcd_i2c_t *lcd,
    i2c_master_bus_handle_t bus,
    uint8_t address
);

// Xóa màn hình
esp_err_t lcd_clear(lcd_i2c_t *lcd);

// Thiết lập vị trí con trỏ
esp_err_t lcd_set_cursor(
    lcd_i2c_t *lcd,
    uint8_t col,
    uint8_t row
);

// Hiển thị chuỗi
esp_err_t lcd_print(
    lcd_i2c_t *lcd,
    const char *text
);

// Điều khiển đèn nền
esp_err_t lcd_backlight(
    lcd_i2c_t *lcd,
    uint8_t enable
);

#endif // LCD_I2C_H