the code with switch cases

```c
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "secrets.h"

#define TRAFFIC_LIGHT_PERIOD_MS 1000
#define WIFI_CONNECTED_BIT BIT0

static const char *TAG = "traffic_mqtt";
static EventGroupHandle_t s_wifi_event_group;
static esp_mqtt_client_handle_t mqtt_client = NULL;

// the different traffic light states
typedef enum
{
    LIGHT_STATE_GREEN,
    LIGHT_STATE_YELLOW,
    LIGHT_STATE_RED
} light_state_t;

struct traffic_light
{
    int red_gpio;
    int yellow_gpio;
    int green_gpio;
    const char *mqtt_topic;
    light_state_t state; // Each light tracks its own state
};

struct traffic_light light1 = {
    .red_gpio = GPIO_NUM_32,
    .yellow_gpio = GPIO_NUM_33,
    .green_gpio = GPIO_NUM_25,
    .mqtt_topic = "traffic/light1",
    .state = LIGHT_STATE_GREEN,
};
struct traffic_light light2 = {
    .red_gpio = GPIO_NUM_26,
    .yellow_gpio = GPIO_NUM_27,
    .green_gpio = GPIO_NUM_14,
    .mqtt_topic = "traffic/light2",
    .state = LIGHT_STATE_GREEN,
};

// Handles Wi-Fi connection events
static void mqtt_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGI(TAG, "Wi-Fi disconnected, retrying...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Connected! ESP32 IP: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &mqtt_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &mqtt_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
}

static void mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = BROKER_URI,
    };
    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_start(mqtt_client);
}

void setup_light_gpios(struct traffic_light *l)
{
    gpio_reset_pin(l->red_gpio);
    gpio_reset_pin(l->yellow_gpio);
    gpio_reset_pin(l->green_gpio);
    ESP_ERROR_CHECK(gpio_set_direction(l->red_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(l->yellow_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(l->green_gpio, GPIO_MODE_OUTPUT));
}

// Function to update physical pins and publish MQTT based on a light's current state (green-->yellow-->red)
void update_traffic_light(struct traffic_light *l) // *1
{
    switch (l->state)
    {
    case LIGHT_STATE_GREEN:
        gpio_set_level(l->red_gpio, 0);
        gpio_set_level(l->yellow_gpio, 0);
        gpio_set_level(l->green_gpio, 1);
        esp_mqtt_client_publish(mqtt_client, l->mqtt_topic, "GREEN", 0, 1, 0);
        break;

    case LIGHT_STATE_YELLOW:
        gpio_set_level(l->red_gpio, 0);
        gpio_set_level(l->yellow_gpio, 1);
        gpio_set_level(l->green_gpio, 0);
        esp_mqtt_client_publish(mqtt_client, l->mqtt_topic, "YELLOW", 0, 1, 0);
        break;

    case LIGHT_STATE_RED:
        gpio_set_level(l->red_gpio, 1);
        gpio_set_level(l->yellow_gpio, 0);
        gpio_set_level(l->green_gpio, 0);
        esp_mqtt_client_publish(mqtt_client, l->mqtt_topic, "RED", 0, 1, 0);
        break;
    }
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_sta();
    mqtt_app_start();

    setup_light_gpios(&light1);
    setup_light_gpios(&light2);

    while (1)
    {
        // green
        light1.state = LIGHT_STATE_GREEN;
        light2.state = LIGHT_STATE_GREEN;
        update_traffic_light(&light1);
        update_traffic_light(&light2);
        ESP_LOGI(TAG, "Both lights green");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        // yellow
        light1.state = LIGHT_STATE_YELLOW;
        light2.state = LIGHT_STATE_YELLOW;
        update_traffic_light(&light1);
        update_traffic_light(&light2);
        ESP_LOGI(TAG, "Both lights yellow");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        // red
        light1.state = LIGHT_STATE_RED;
        light2.state = LIGHT_STATE_RED;
        update_traffic_light(&light1);
        update_traffic_light(&light2);
        ESP_LOGI(TAG, "Both lights red");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));
    }
}
```
