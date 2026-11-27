
#ifndef MQ_2_H
#define MQ_2_H

#include <stdbool.h>
#include "esp_err.h"

/* Khoi tao ADC cho cam bien MQ-2 */
esp_err_t mq2_init(void);

/* Doc gia tri ADC raw */
esp_err_t mq2_read_raw(int *raw);

/* Doc dien ap ADC (mV) */
esp_err_t mq2_read_voltage(int *millivolts);

#endif /* MQ_2_H */
