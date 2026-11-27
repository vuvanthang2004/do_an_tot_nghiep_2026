
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "driver/i2c_master.h"

#include "app_wifi.h"
#include "app_mqtt.h"
#include "app_device.h"
#include "app_control.h"

#include "sensor_data.h"
#include "sensor_process.h"

#include "lcd_i2c.h"


// ==================================================
// CAU HINH
// ==================================================

static const char *TAG = "MAIN";

#define SENSOR_TASK_DELAY_MS    2000

#define LCD1_ADDRESS            0x20
#define LCD2_ADDRESS            0x21


// ==================================================
// KHAI BAO LCD
// ==================================================

static i2c_master_bus_handle_t i2c_bus = NULL;

static lcd_i2c_t lcd_sensor;
static lcd_i2c_t lcd_device;


// ==================================================
// KHOI TAO LCD
// ==================================================

static esp_err_t lcd_app_init(void)
{
    esp_err_t ret;

    // Khoi tao I2C bus
    ret = lcd_i2c_bus_init(&i2c_bus);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed");
        return ret;
    }

    // Khoi tao LCD hien thi cam bien
    ret = lcd_i2c_init(
        &lcd_sensor,
        i2c_bus,
        LCD1_ADDRESS
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD sensor init failed");
        return ret;
    }

    // Khoi tao LCD hien thi thiet bi
    ret = lcd_i2c_init(
        &lcd_device,
        i2c_bus,
        LCD2_ADDRESS
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LCD device init failed");
        return ret;
    }

    // Bat den nen
    lcd_backlight(&lcd_sensor, 1);
    lcd_backlight(&lcd_device, 1);

    // Xoa man hinh
    lcd_clear(&lcd_sensor);
    lcd_clear(&lcd_device);

    lcd_set_cursor(&lcd_sensor, 0, 0);
    lcd_print(&lcd_sensor, "AIR QUALITY SYS");

    lcd_set_cursor(&lcd_device, 0, 0);
    lcd_print(&lcd_device, "DEVICE CONTROL");

    vTaskDelay(pdMS_TO_TICKS(1000));

    return ESP_OK;
}


// ==================================================
// HAM HIEN THI MOT DONG LCD 16x2
// ==================================================

static void lcd_print_line(
    lcd_i2c_t *lcd,
    uint8_t row,
    const char *text
)
{
    char line[17];

    snprintf(line, sizeof(line), "%-16.16s", text);

    lcd_set_cursor(lcd, 0, row);
    lcd_print(lcd, line);
}


// ==================================================
// CAP NHAT LCD CAM BIEN
// ==================================================

static void lcd_update_sensor(
    const sensor_processed_data_t *sensor
)
{
    char line[32];

    // Dong 1: Nhiet do va do am
    if (sensor->temperature_valid &&
        sensor->humidity_valid) {

        snprintf(
            line,
            sizeof(line),
            "T:%.1fC H:%.1f%%",
            sensor->data.temperature_c,
            sensor->data.humidity_pct
        );

    } else {
        snprintf(line, sizeof(line), "DHT11: ERROR");
    }

    lcd_print_line(&lcd_sensor, 0, line);


    // Dong 2: Gia tri ADC cam bien bui
    if (sensor->dust_valid) {

        snprintf(
            line,
            sizeof(line),
            "DUST:%d",
            sensor->data.dust_raw
        );

    } else {
        snprintf(line, sizeof(line), "DUST: ERROR");
    }

    lcd_print_line(&lcd_sensor, 1, line);
}


// ==================================================
// CAP NHAT LCD THIET BI
// ==================================================

static void lcd_update_device(void)
{
    char line[32];

    bool fan = app_control_get_fan_state();
    bool tec = app_control_get_tec_state();
    bool ion = app_control_get_ion_state();

    bool buzzer = app_control_get_buzzer_state();
    bool status_led = app_control_get_status_led_state();

    app_control_mode_t mode = app_control_get_mode();


    // Dong 1: Trang thai FAN va TEC
    snprintf(
        line,
        sizeof(line),
        "FAN:%s TEC:%s",
        fan ? "ON" : "OFF",
        tec ? "ON" : "OFF"
    );

    lcd_print_line(&lcd_device, 0, line);


    // Dong 2: ION va che do
    snprintf(
        line,
        sizeof(line),
        "ION:%s %s",
        ion ? "ON" : "OFF",
        mode == APP_MODE_AUTO ? "AUTO" : "MANUAL"
    );

    lcd_print_line(&lcd_device, 1, line);


    // Ghi log trang thai canh bao
    ESP_LOGI(
        TAG,
        "BUZZER:%s | STATUS_LED:%s",
        buzzer ? "ON" : "OFF",
        status_led ? "ON" : "OFF"
    );
}


// ==================================================
// GUI DU LIEU CAM BIEN LEN MQTT
// ==================================================

static void mqtt_publish_sensor(
    const sensor_processed_data_t *sensor
)
{
    char json[256];

    if (!app_mqtt_is_connected()) {
        ESP_LOGW(TAG, "MQTT not connected");
        return;
    }

    snprintf(
        json,
        sizeof(json),
        "{"
            "\"temperature\":%.1f,"
            "\"humidity\":%.1f,"
            "\"mq2\":%d,"
            "\"pm25\":%d,"
            "\"temperature_valid\":%s,"
            "\"humidity_valid\":%s,"
            "\"mq2_valid\":%s,"
            "\"dust_valid\":%s"
        "}",
        sensor->data.temperature_c,
        sensor->data.humidity_pct,
        sensor->data.mq2_raw,
        sensor->data.dust_raw,

        sensor->temperature_valid ? "true" : "false",
        sensor->humidity_valid ? "true" : "false",
        sensor->mq2_valid ? "true" : "false",
        sensor->dust_valid ? "true" : "false"
    );

    esp_err_t ret = app_mqtt_publish_sensor_json(json);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Published sensor data: %s", json);
    } else {
        ESP_LOGE(TAG, "Publish sensor failed: %s",
                 esp_err_to_name(ret));
    }
}


// ==================================================
// GUI TRANG THAI THIET BI LEN MQTT
// ==================================================

static void mqtt_publish_device(void)
{
    char json[256];

    if (!app_mqtt_is_connected()) {
        return;
    }

    snprintf(
        json,
        sizeof(json),
        "{"
            "\"fan\":%s,"
            "\"tec\":%s,"
            "\"ion\":%s,"
            "\"buzzer\":%s,"
            "\"status_led\":%s,"
            "\"mode\":\"%s\""
        "}",
        app_control_get_fan_state() ? "true" : "false",
        app_control_get_tec_state() ? "true" : "false",
        app_control_get_ion_state() ? "true" : "false",
        app_control_get_buzzer_state() ? "true" : "false",
        app_control_get_status_led_state() ? "true" : "false",
        app_control_get_mode() == APP_MODE_AUTO ? "AUTO" : "MANUAL"
    );

    esp_err_t ret = app_mqtt_publish_device_status(json);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Publish device status failed");
    }
}


// ==================================================
// TASK DOC VA XU LY CAM BIEN
// ==================================================

static void sensor_task(void *arg)
{
    sensor_data_t raw_data;

    sensor_processed_data_t processed_data;

    while (1) {

        // 1. Doc du lieu tu 3 cam bien
        esp_err_t ret = sensor_data_read(&raw_data);

        if (ret != ESP_OK) {
            ESP_LOGW(
                TAG,
                "Some sensor read failed: %s",
                esp_err_to_name(ret)
            );
        }

        // 2. Xu ly va kiem tra du lieu
        ret = sensor_process_data(
            &raw_data,
            &processed_data
        );

        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Sensor processing failed");
            vTaskDelay(pdMS_TO_TICKS(SENSOR_TASK_DELAY_MS));
            continue;
        }

        // 3. In du lieu ra Serial Monitor
        ESP_LOGI(
            TAG,
            "TEMP: %.1f C | HUM: %.1f %%",
            processed_data.data.temperature_c,
            processed_data.data.humidity_pct
        );

        ESP_LOGI(
            TAG,
            "MQ2 RAW: %d | DUST RAW: %d",
            processed_data.data.mq2_raw,
            processed_data.data.dust_raw
        );

        // 4. Gui du lieu cam bien len Backend
        mqtt_publish_sensor(&processed_data);

        // 5. Cap nhat LCD
        lcd_update_sensor(&processed_data);

        lcd_update_device();

        // 6. Gui trang thai thiet bi len Backend
        mqtt_publish_device();

        // DHT11 can khoang cach doc toi thieu 2 giay
        vTaskDelay(pdMS_TO_TICKS(SENSOR_TASK_DELAY_MS));
    }
}


// ==================================================
// HAM MAIN
// ==================================================

void app_main(void)
{
    ESP_LOGI(TAG, "AIR QUALITY SYSTEM STARTING");


    // 1. Khoi tao WiFi
    ESP_ERROR_CHECK(app_wifi_init());

    ESP_LOGI(TAG, "Waiting for WiFi...");

    ESP_ERROR_CHECK(
        app_wifi_wait_connected(portMAX_DELAY)
    );

    ESP_LOGI(TAG, "WiFi connected");


    // 2. Khoi tao cac thiet bi GPIO
    ESP_ERROR_CHECK(app_device_init());

    ESP_LOGI(TAG, "Device GPIO initialized");


    // 3. Khoi tao cac cam bien
    ESP_ERROR_CHECK(sensor_data_init());

    ESP_LOGI(TAG, "Sensors initialized");


    // 4. Khoi tao LCD
    ESP_ERROR_CHECK(lcd_app_init());

    ESP_LOGI(TAG, "LCD initialized");


    // 5. Khoi tao MQTT
    ESP_ERROR_CHECK(app_mqtt_init());

    ESP_LOGI(TAG, "MQTT initialized");


    // 6. Khoi tao dieu khien AUTO/MANUAL
    ESP_ERROR_CHECK(app_control_init());

    ESP_LOGI(TAG, "Control initialized");


    // 7. Tao task doc cam bien
    BaseType_t task_ret = xTaskCreate(
        sensor_task,
        "sensor_task",
        4096,
        NULL,
        5,
        NULL
    );

    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "Cannot create sensor task");
        return;
    }

    ESP_LOGI(TAG, "AIR QUALITY SYSTEM STARTED");
}
