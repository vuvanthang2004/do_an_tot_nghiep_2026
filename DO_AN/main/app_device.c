#include "app_device.h"
#include "driver/gpio.h"

/* GPIO dieu khien transistor va relay */
#define FAN_RELAY_GPIO    GPIO_NUM_15
#define TEC_RELAY_GPIO    GPIO_NUM_18
#define ION_RELAY_GPIO    GPIO_NUM_19

#define BUZZER_GPIO          GPIO_NUM_2
#define STATUS_LED_GPIO      GPIO_NUM_19

#define RELAY_ACTIVE_LEVEL    1
#define RELAY_INACTIVE_LEVEL  0

// Mức bật/tắt buzzer và LED
#define BUZZER_ON_LEVEL      1
#define BUZZER_OFF_LEVEL     0

#define STATUS_LED_ON_LEVEL  1
#define STATUS_LED_OFF_LEVEL 0

/* hàm điều khiển các chân gpio lên mức cao */
static esp_err_t output_set_state(gpio_num_t gpio,
                                  bool on,
                                  int active_level,
                                  int inactive_level)
{
    int level = on ? active_level : inactive_level;

    return gpio_set_level(gpio, level);
}

static esp_err_t relay_set_state(gpio_num_t gpio, bool on)
{
    int level = on ? RELAY_ACTIVE_LEVEL : RELAY_INACTIVE_LEVEL;

    return gpio_set_level(gpio, level);
}

/* khởi tạo GPIO */
esp_err_t app_device_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask =
            (1ULL << FAN_RELAY_GPIO) |(1ULL << TEC_RELAY_GPIO) | (1ULL << ION_RELAY_GPIO)| (1ULL << BUZZER_GPIO) |(1ULL << STATUS_LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t ret = gpio_config(&io_conf);

    if (ret != ESP_OK) {
        return ret;
    }

    /* đặt các chân gpio trở về trạng thái 0 tại thời điểm ban đầu( trạng thái tắt) */
    ret = gpio_set_level(FAN_RELAY_GPIO, RELAY_INACTIVE_LEVEL);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(TEC_RELAY_GPIO, RELAY_INACTIVE_LEVEL);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = gpio_set_level(ION_RELAY_GPIO, RELAY_INACTIVE_LEVEL);
    if (ret != ESP_OK) {
        return ret;
    }

        ret = buzzer_set_state(false);
    if (ret != ESP_OK) return ret;

    ret = status_led_set_state(false);
    if (ret != ESP_OK) return ret;

    return ret;
}

/* bật quạt fan */
esp_err_t fan_set_state(bool on)
{
    return relay_set_state(FAN_RELAY_GPIO, on);
}

/* bật thiết bị làm mát TEC */
esp_err_t tec_set_state(bool on)
{
    return relay_set_state(TEC_RELAY_GPIO, on);
}

/* bật thiết bị tạo ion âm ION */
esp_err_t ion_set_state(bool on)
{
    return relay_set_state(ION_RELAY_GPIO, on);
}

// ================= BUZZER =================

esp_err_t buzzer_set_state(bool on)
{
    return output_set_state(
        BUZZER_GPIO,
        on,
        BUZZER_ON_LEVEL,
        BUZZER_OFF_LEVEL
    );
}


// ================= STATUS LED =================

esp_err_t status_led_set_state(bool on)
{
    return output_set_state(
        STATUS_LED_GPIO,
        on,
        STATUS_LED_ON_LEVEL,
        STATUS_LED_OFF_LEVEL
    );
}