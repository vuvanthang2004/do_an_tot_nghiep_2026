
#ifndef SHARP_GP2Y1010AU0F_H
#define SHARP_GP2Y1010AU0F_H

#include "esp_err.h"

/* Khoi tao cam bien Sharp GP2Y1010AU0F */
esp_err_t sharp_gp2y1010_init(void);

/* Doc gia tri ADC raw tu cam bien bui */
esp_err_t sharp_gp2y1010_read_raw(int *raw);

#endif /* SHARP_GP2Y1010AU0F_H */
