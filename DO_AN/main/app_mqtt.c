#include "app_mqtt.h"
#include <string.h>
#include "esp_err.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_event.h"
#include "json.h"

#define MQTT_TOPIC_SENSOR     "lab/air/sensor"
#define MQTT_TOPIC_COMMAND    "lab/air/command"
#define MQTT_TOPIC_DEVICE     "lab/air/device_status"

static const char *TAG = "MQTT";
static esp_mqtt_client_handle_t client = NULL;
static bool mqtt_connected = false;
static app_mqtt_message_cb_t message_callback = NULL;
static int msg_id=0; 


void app_mqtt_register_message_callback( app_mqtt_message_cb_t callback )
{
    message_callback = callback;
}
/*handler nghia la ham su ly su kien*/
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data){
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t )event_data;
    switch((esp_mqtt_event_id_t)event_id){
        case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connect to broker");
        esp_mqtt_client_subscribe( event->client, "lab/air/command",1);
        break;
        case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG,"mqtt khong ket noi duoc");
        break;
        case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "mqtt da dang ky thanh cong");
        break;
        case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "mqtt khong dang ky duoc");
        break;
        case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "mqtt da publish thanh cong");
        break;
        case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "received mqtt message");
        ESP_LOGI(TAG, " Topic %.*s",event-> topic_len, event->topic);
        ESP_LOGI(TAG, "Data &.*s", event->data_len, event-> data);
        break;
        case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT error");
        break;

        default:
        ESP_LOGI(TAG, " other mqtt event");
    }

}

esp_err_t wifi_init(){
    esp_mqtt_client_config_t wifi_init ={
        .broker.address.uri = "mqtt://192.168.0.103:1883"
    };
     client = esp_mqtt_client_init(&wifi_init);
    if(client == NULL){
        ESP_LOGE(TAG, "khoi tao mqtt client that bai");
        return ESP_FAIL;
    }
    esp_mqtt_client_register_event (client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_err_t err = esp_mqtt_client_start(client);
    if(err!= ESP_OK){
        ESP_LOGE(TAG," MQTT start failed");
        return err;
    }
    return ESP_OK;
}

esp_err_t mqtt_publish_sensor(char *json_string){
    if(client ==NULL || json_string == NULL){
        return ESP_ERR_INVALID_ARG;
    }
    int msg_id = esp_mqtt_client_publish(client,"lab/air/sensor", json_string,0,1, 0);
    if(msg_id< 0){
        ESP_LOGE(TAG, "mqtt publish failed");
        return ESP_FAIL;
    }
    return ESP_OK;
}
