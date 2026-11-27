
#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>
#include "esp_err.h"

/* Cau truc luu du lieu doc duoc tu DHT11 */
typedef struct {
    uint8_t humidity_pct;
    uint8_t temperature_c;
} dht11_data_t;

/* Khoi tao GPIO giao tiep voi DHT11 */
esp_err_t dht11_init(void);

/* Doc du lieu nhiet do va do am */
esp_err_t dht11_read(dht11_data_t *data);

#endif /* DHT11_H */
