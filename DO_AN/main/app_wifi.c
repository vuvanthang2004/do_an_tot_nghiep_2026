
#include "app_wifi.h"
#include <stdbool.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/event_groups.h"


#define WIFI_SSID       "TP-Link_4CC4"
#define WIFI_PASSWORD   "93945271"

/* Bit báo hiệu đã kết nối Wi-Fi và nhận IP */
#define WIFI_CONNECTED_BIT BIT0

static const char *TAG = "APP_WIFI";
static EventGroupHandle_t wifi_event_group;
static bool wifi_initialized = false;
static esp_event_handler_instance_t wifi_handler_instance;
static esp_event_handler_instance_t ip_handler_instance;


esp_err_t netif_init(){
    esp_err_t err = esp_netif_init();
    if( err != ESP_OK){
        return err;
    }
    return ESP_OK;
}
esp_err_t loop_create(){
    esp_err_t err = esp_event_loop_create_default();
    if(err !=ESP_OK){
        return err;
    }
    return ESP_OK;
}

static void wifi_event_handler( void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data){
    if (event_base == WIFI_EVENT &&
    event_id == WIFI_EVENT_STA_START)
{
    esp_err_t err = esp_wifi_connect();

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Khong the bat dau ket noi: %s",
                 esp_err_to_name(err));
    }
}
    else if (event_base == WIFI_EVENT &&
         event_id == WIFI_EVENT_STA_DISCONNECTED)
{
    xEventGroupClearBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT
    );

    esp_err_t err = esp_wifi_connect();
}
else if (event_base == IP_EVENT &&
         event_id == IP_EVENT_STA_GOT_IP)
{
    ip_event_got_ip_t *event =
        (ip_event_got_ip_t *)event_data;

    ESP_LOGI(TAG, "Wi-Fi got IP: " IPSTR,
             IP2STR(&event->ip_info.ip));

    if (event->ip_changed) {
        ESP_LOGW(TAG, "IP address has changed!");

        // Dong socket cu va tao lai neu can
    }

    xEventGroupSetBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT
    );
}
}

esp_err_t wifi_event_register(void)
{
    esp_err_t err;

    err = esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        wifi_event_handler,
        NULL
    );

    if (err != ESP_OK) {
        return err;
    }

    err = esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        wifi_event_handler,
        NULL
    );

    return err;
}

esp_err_t netif_create_default_wifi_station(){
    esp_netif_t *err = esp_netif_create_default_wifi_sta();
    if( err == NULL){
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t wifi_init(void){
    wifi_init_config_t wifi_init = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t err= esp_wifi_init(&wifi_init);
    if(err!= ESP_OK){
        return err;
    }
    return ESP_OK;
}

esp_err_t set_mode(void){
    esp_err_t err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err!=ESP_OK){
        return err;
    }
    return ESP_OK;
}

esp_err_t set_config(void){
    wifi_config_t cfg ={
        .sta={
            .ssid="TP-Link-4CC4",
            .password="93945271",
        },
    };
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &cfg );
    if(err!=ESP_OK){
        return err;
    }
    return ESP_OK;
}

esp_err_t start(void){
    esp_err_t err = esp_wifi_start();
    if(err!= ESP_OK){
        return err;
    }
    return ESP_OK;
}

esp_err_t connect(void){
    esp_err_t err = esp_wifi_connect();
    if(err != ESP_OK){
        return err;
    }
    return ESP_OK;
}

void app_main(void)
{
    esp_err_t err;

    // 1. Initialize NVS
    err = nvs_flash_init();

    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS initialization failed");
        return;
    }

    // 2. Initialize TCP/IP stack
    err = netif_init();
    if (err != ESP_OK) return;

    // 3. Create default event loop
    err = loop_create();
    if (err != ESP_OK) return;

    // 4. Create default Wi-Fi station
    err = netif_create_default_wifi_station();
    if (err != ESP_OK) return;

    // 5. Create Event Group
    wifi_event_group = xEventGroupCreate();

    if (wifi_event_group == NULL) {
        ESP_LOGE(TAG, "Event Group creation failed");
        return;
    }

    // 6. Register event handlers
    err = wifi_event_register();
    if (err != ESP_OK) return;

    // 7. Initialize Wi-Fi driver
    err = wifi_init();
    if (err != ESP_OK) return;

    // 8. Set Wi-Fi mode
    err = set_mode();
    if (err != ESP_OK) return;

    // 9. Set Wi-Fi configuration
    err = set_config();
    if (err != ESP_OK) return;

    // 10. Start Wi-Fi
    err = start();
    if (err != ESP_OK) return;

    // 11. Wait until Wi-Fi gets IP
    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        portMAX_DELAY
    );

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Wi-Fi is ready!");
    }
}