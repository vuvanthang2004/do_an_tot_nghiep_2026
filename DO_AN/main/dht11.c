#include "dht11.h"
#include <stdint.h>
#include <stddef.h>
#include "driver/gpio.h"
#include "esp_rom_sys.h"

// cấu hình dht11
#define DHT11_GPIO          GPIO_NUM_27
#define DHT11_TIMEOUT_US    100

// Khai báo trước các hàm nội bộ
static esp_err_t dht11_wait_level(int level);

static esp_err_t dht11_read_byte(uint8_t *value);
// cấu hình và khởi tạo chân gpio
esp_err_t dht11_init(void)
{
    gpio_config_t io_config = {
        .pin_bit_mask = 1ULL << DHT11_GPIO,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&io_config);

    if (err != ESP_OK) {
        return err;
    }
    return gpio_set_level(DHT11_GPIO, 1);
}

// đọc dữ liệu dht11
esp_err_t dht11_read(dht11_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t bytes[5] = {0};
 // esp kéo data xuống thấp để bắt đầu quá trình gửi dữ liệu
    esp_err_t err = gpio_set_level(DHT11_GPIO, 0);
    if (err != ESP_OK) {
        return err;
    }

    // dht 11 cần xung tối thiểu 1ms để biết được dht11 cần giao tiếp với esp
    esp_rom_delay_us(1000);

    // thả data lên cao
    err = gpio_set_level(DHT11_GPIO, 1);

    if (err != ESP_OK) {
        return err;
    }
// thời gian để cho dht chuyển sang chế độ chuyền dữ liệu về esp
    esp_rom_delay_us(30);
    // 3. gpio chuyển sang chế độ input để nhận dữ liệu
    err = gpio_set_direction(DHT11_GPIO,GPIO_MODE_INPUT );
    if (err != ESP_OK) {
        goto cleanup;
    }
    // chờ tín hiệu phản hồi của dht11
    err = dht11_wait_level(0);
    if (err != ESP_OK) {
        goto cleanup;
    }
    err = dht11_wait_level(1);
    if (err != ESP_OK) {
        goto cleanup;
    }
    err = dht11_wait_level(0);
    if (err != ESP_OK) {
        goto cleanup;
    }

    // 5. Doc 5 byte = 40 bit
    for (int i = 0; i < 5; i++) {
        err = dht11_read_byte(&bytes[i]);
        if (err != ESP_OK) {
            goto cleanup;
        }
    }
    // 6. Kiem tra checksum xem du lieu nhan ve co bi loi hay khong
    uint8_t checksum = (uint8_t)(
        bytes[0] + bytes[1] + bytes[2] + bytes[3]
    );
    if (checksum != bytes[4]) {
        err = ESP_ERR_INVALID_CRC;
        goto cleanup;
    }
    // Lay phan nguyen cua do am va nhiet do
    data->humidity_pct = bytes[0];
    data->temperature_c = bytes[2];
    err = ESP_OK;

cleanup:
    // Dua GPIO ve open-drain output va tha DATA len cao
    gpio_set_direction(
        DHT11_GPIO,
        GPIO_MODE_INPUT_OUTPUT_OD
    );

    gpio_set_level(DHT11_GPIO, 1);

    return err;
}
// ham tinh xem thoi gian phan hoi cua dht ve cho esp
static esp_err_t dht11_wait_level(int level)
{
    int elapsed = 0;
    while (gpio_get_level(DHT11_GPIO) != level) {
        if (elapsed >= 100) {
            return ESP_ERR_TIMEOUT;
        }
        esp_rom_delay_us(1);
        elapsed++;
    }
    return ESP_OK;
}

// đọc 1 byte dữ liệu từ dht11
static esp_err_t dht11_read_byte(uint8_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t result = 0;

    for (int i = 0; i <= 7; i++) {
        // chờ tín hiệu bắt đầu bit
        esp_err_t err = dht11_wait_level(0);
        if (err != ESP_OK) {
            return err;
        }
        // chờ xung cao
        err = dht11_wait_level(1);
        if (err != ESP_OK) {
            return err;
        }
        // đo thời gian ở mức cao
        int high_time = 0;
        while (gpio_get_level(DHT11_GPIO) == 1) {
            if (high_time >= DHT11_TIMEOUT_US) {
                return ESP_ERR_TIMEOUT;
            }

            esp_rom_delay_us(1);
            high_time++;
        }

        // Dich bit sang trai de tao byte
        result = result >> 1;

        // độ dài ở xung high lâu hơn 50us thì đó là bit 1
        if (high_time > 50) {
            result = result | 1;
        }
    }

    *value = result;

    return ESP_OK;
}
