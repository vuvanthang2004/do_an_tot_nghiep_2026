#include "app_device.h"
#include "driver/gpio.h"

static esp_err_t output_set_state(gpio_num_t gpio, bool on, int active_level, int inactive_level)
{
    int level = on ? active_level : inactive_level;
    return gpio_set_level(gpio, level);
}

static esp_err_t relay_set_state(gpio_num_t gpio, bool on)
{
    int level = on ? 1 : 0;
    return gpio_set_level(gpio, level);
}

/* khởi tạo GPIO */
esp_err_t app_device_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << GPIO_NUM_15) |(1ULL << GPIO_NUM_18) | (1ULL << GPIO_NUM_19)| (1ULL << GPIO_NUM_12) |(1ULL << GPIO_NUM_2),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t ret = gpio_config(&io_conf);

    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(GPIO_NUM_15, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(GPIO_NUM_18, 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(GPIO_NUM_19 , 0);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = buzzer_set_state(false);
    if (ret != ESP_OK) return ret;

    ret = status_led_set_state(false);
    if (ret != ESP_OK) return ret;

    return ret;
}

esp_err_t fan_set_state(bool on)
{
    return relay_set_state(GPIO_NUM_15, on);
}

esp_err_t tec_set_state(bool on)
{
    return relay_set_state(GPIO_NUM_18, on);
}

esp_err_t ion_set_state(bool on)
{
    return relay_set_state(GPIO_NUM_19, on);
}

esp_err_t buzzer_set_state(bool on)
{
    return output_set_state( GPIO_NUM_12, on, 1, 0 );
}

esp_err_t status_led_set_state(bool on)
{
    return output_set_state( GPIO_NUM_2, on, 1, 0 );
}