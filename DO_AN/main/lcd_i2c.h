
#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

/* Cau truc quan ly LCD I2C */
typedef struct {
    i2c_master_dev_handle_t dev;
    uint8_t backlight;
} lcd_i2c_t;

/* Khoi tao bus I2C */
esp_err_t lcd_i2c_bus_init(i2c_master_bus_handle_t *i2c_bus);

/* Khoi tao LCD voi dia chi I2C */
esp_err_t lcd_i2c_init(
    lcd_i2c_t *lcd,
    i2c_master_bus_handle_t bus,
    uint8_t address
);

/* Xoa noi dung LCD */
esp_err_t lcd_clear(lcd_i2c_t *lcd);

/* Dat vi tri con tro */
esp_err_t lcd_set_cursor(
    lcd_i2c_t *lcd,
    uint8_t col,
    uint8_t row
);

/* Hien thi chuoi */
esp_err_t lcd_print(
    lcd_i2c_t *lcd,
    const char *text
);

/* Dieu khien den nen */
esp_err_t lcd_backlight(
    lcd_i2c_t *lcd,
    uint8_t enable
);

#endif /* LCD_I2C_H */
