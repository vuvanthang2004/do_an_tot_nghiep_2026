#include "app_mqtt.h"
#include <string.h>
#include "esp_err.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_event.h"
#include "json.h"

#define MQTT_BROKER_URI       "mqtt://192.168.0.103:1883"
#define MQTT_TOPIC_SENSOR     "lab/air/sensor"
#define MQTT_TOPIC_COMMAND    "lab/air/command"
#define MQTT_TOPIC_DEVICE     "lab/air/device_status"

static const char *TAG = "MQTT";
static esp_mqtt_client_handle_t mqtt_client = NULL;
static bool mqtt_connected = false;
static app_mqtt_message_cb_t message_callback = NULL;
static int msg_id=0; 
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
    esp_mqtt_client_config_t wifi_config ={
        .broker.address.uri = "mqtt://192.168.0.103:1883"
    };
    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&wifi_config);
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
esp_err_t mqtt_publish_sensor( const char *payload){
    if(mqtt_client ==NULL){
        return ESP_ERR_INVALID_ARG;
    }
    int msg_id = esp_mqtt_client_publish(mqtt_client,"lab/air/sensor",payload,0,1, 0);
    if(msg_id< 0){
        ESP_LOGE(TAG, "mqtt publish failed");
        return ESP_FAIL;
    }
}

/*
 * Đăng ký hàm nhận thông điệp từ Backend
 */
void app_mqtt_register_message_callback(
    app_mqtt_message_cb_t callback)
{
    message_callback = callback;
}

/*
 * hàm xử lý các sự kiện MQTT trong chương trình ESP32, Nó chứa những công việc cần thực hiện khi MQTT xảy ra sự kiện
 */
static void mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{
    esp_mqtt_event_handle_t event =
        (esp_mqtt_event_handle_t)event_data;
    switch ((esp_mqtt_event_id_t)event_id)
    {
        case MQTT_EVENT_CONNECTED:
        {
            mqtt_connected = true;

            ESP_LOGI(TAG, "đã kết nối với mqtt broker");

            /*
             * esp_mqtt_client_subscribe là hàm có kiểu trả về là int, nếu đăng ký thành công topic thì về 1, còn không được thì trả về -1
             */
            int msg_id = esp_mqtt_client_subscribe(
                event->client,/*event là một con trỏ trỏ tới địa chỉ của một cục dữ liệu lớn, trong dữ liệu lớn đấy có chứa
                rất nhiều trường, trong trường này có chứa client, client chứa địa chỉ tới mqtt client*/
                MQTT_TOPIC_COMMAND,/*chuyển hết các dữ liệu từ backend về topic này cho tôi*/
                1
            );

            ESP_LOGI(TAG,
                     "Subscribe topic %s, msg_id=%d",
                     MQTT_TOPIC_COMMAND,
                     msg_id);

            break;
        }

        case MQTT_EVENT_DISCONNECTED:
        {
            mqtt_connected = false;

            ESP_LOGW(TAG, "mất kết nối với MQTT Broker");

            /*
             * MQTT client sẽ tự thử kết nối lại
             * theo cơ chế của ESP-MQTT.
             */
            break;
        }

        case MQTT_EVENT_SUBSCRIBED:
        {
            ESP_LOGI(TAG,
                     "Subscribe thanh cong, msg_id=%d",
                     event->msg_id);
            break;
        }

        case MQTT_EVENT_PUBLISHED:
        {
            ESP_LOGI(TAG,
                     "Publish thanh cong, msg_id=%d",
                     event->msg_id);
            break;
        }

        case MQTT_EVENT_DATA:
        {
            /*
             * Ví dụ này chỉ xử lý message nằm trọn
             * trong một MQTT_EVENT_DATA.
             * Payload lệnh nên ngắn và không bị chia mảnh.
             */
            if (event->current_data_offset != 0 ||
                event->data_len != event->total_data_len)
            {
                ESP_LOGW(TAG,
                         "MQTT message bị chia thành nhiều phần");
                break;
            }

            /*
             * Dữ liệu MQTT không đảm bảo kết thúc bằng '\0'.
             * Tạo bản sao có ký tự kết thúc chuỗi.
             */
            char topic[128];
            char payload[512];

            if (event->topic_len <= 0 ||
                event->topic_len >= sizeof(topic) ||
                event->data_len < 0 ||
                event->data_len >= sizeof(payload))
            {
                ESP_LOGW(TAG,
                         "Topic hoac payload qua dai");
                break;
            }

            memcpy(topic, event->topic, event->topic_len);
            topic[event->topic_len] = '\0';

            memcpy(payload, event->data, event->data_len);
            payload[event->data_len] = '\0';

            ESP_LOGI(TAG, "Nhan topic: %s", topic);
            ESP_LOGI(TAG, "Payload: %s", payload);

            /*
             * Chuyển dữ liệu cho module điều khiển xử lý.
             * Không bật relay trực tiếp tại đây.
             */
            if (message_callback != NULL)
            {
                message_callback(topic, payload);
            }

            break;
        }

        case MQTT_EVENT_ERROR:
        {
            ESP_LOGE(TAG, "MQTT co loi");

            if (event->error_handle != NULL)
            {
                ESP_LOGE(TAG,
                         "MQTT error type: %d",
                         event->error_handle->error_type);
            }

            break;
        }

        default:
        {
            break;
        }
    }
}


/* Khởi tạo MQTT client */
esp_err_t app_mqtt_init(void)
{
    if (mqtt_client != NULL)
    {
        return ESP_OK;
    }
/*cấu hình mqtt client và chỉ cần địa chỉ của broker thôi*/
    esp_mqtt_client_config_t mqtt_config = {
        .broker.address.uri = MQTT_BROKER_URI,
    };
/*sau khi câu hình xong thì khởi tạo mqtt_client chính là một con trỏ để trỏ tới đối tượng có kiểu dữ liệu là khối struct,
sau đó gán cho nó trỏ tới địa chỉ của khởi tạo client, hàm khởi tạo cần địa chỉ của cấu hình*/
    mqtt_client = esp_mqtt_client_init(&mqtt_config);
/*kiểm tra xem khởi tạo có được hay không*/
    if (mqtt_client == NULL)
    {
        ESP_LOGE(TAG, "không tạo được MQTT client");
        return ESP_FAIL;
    }
/*đăng ký hàm callback để tiếp nhận các thông tin về mqtt client trong quá trình hoạt động*/
    esp_err_t err = esp_mqtt_client_register_event(
        mqtt_client,/*sử dụng biến con trỏ này để cho biết được bạn muốn đăng ký callback cho mqtt client nào*/
        ESP_EVENT_ANY_ID,/*điều này đồng nghĩa với việc bạn muốn nhận tất cả các thông báo về mqtt_client*/
        mqtt_event_handler,/*khi mqtt xảy ra sự kiện sẽ gọi hàm này để xử lý sự kiện*/
        NULL
    );
/*esp_err_t là kiểu dữ liệu được ESP-IDF sử dụng để biểu diễn trạng thái thực hiện của một hàm*/
    if (err != ESP_OK)
    {
        esp_mqtt_client_destroy(mqtt_client);
        mqtt_client = NULL;
        return err;
    }
/*esp_mqtt_client_start() có nhiệm vụ khởi động MQTT client đã được khởi tạo trước đó,
 để ESP32 bắt đầu thực hiện các hoạt động kết nối và giao tiếp MQTT với Broker*/
    err = esp_mqtt_client_start(mqtt_client);

    if (err != ESP_OK)
    {
        esp_mqtt_client_destroy(mqtt_client);
        mqtt_client = NULL;
        return err;
    }

    ESP_LOGI(TAG, "đã khởi động MQTT client");

    return ESP_OK;
}


/*
 * Kiểm tra kết nối MQTT
 */
bool app_mqtt_is_connected(void)
{
    return mqtt_connected;
}


/*
 * Gửi dữ liệu cảm biến dưới dạng JSON
 */
esp_err_t app_mqtt_publish_sensor_json(const char *json)
{
    if (json == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (mqtt_client == NULL || !mqtt_connected)
    {
        return ESP_ERR_INVALID_STATE;
    }

    int msg_id = esp_mqtt_client_publish(
        mqtt_client,/*biến con trỏ giúp xác định được mqtt client cần phải gửi*/
        MQTT_TOPIC_SENSOR,/*đường dẫn logic mà bên gửi gửi vào broker*/
        json,/*chuỗi dữ liệu dạng json*/
        0,      /* Độ dài 0: payload là chuỗi kết thúc bằng '\0' */
        1,      /* QoS 1 */
        0       /* Không retain */
    );

    if (msg_id < 0)
    {
        ESP_LOGE(TAG, "gửi dữ liệu cảm biến thất bại");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG,
             "đã gửi dữ liệu cảm biến thành công, msg_id=%d",
             msg_id);

    return ESP_OK;
}

/* Gửi trạng thái các thiết bị lên broker */
esp_err_t app_mqtt_publish_device_status(const char *json)
{
    if (json == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (mqtt_client == NULL || !mqtt_connected)
    {
        return ESP_ERR_INVALID_STATE;
    }

    int msg_id = esp_mqtt_client_publish(
        mqtt_client,
        MQTT_TOPIC_DEVICE,
        json,
        0,
        1,
        0
    );

    if (msg_id < 0)
    {
        ESP_LOGE(TAG, "gửi trạng thái thiết bị thất bại");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG,
             "đã gửi trạng thái thiết bị, msg_id=%d",
             msg_id);

    return ESP_OK;
}
