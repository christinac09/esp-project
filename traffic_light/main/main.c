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
#include "wifi.h"

#define TRAFFIC_LIGHT_PERIOD_MS 1000
#define WIFI_CONNECTED_BIT BIT0

static const char *TAG = "traffic_mqtt";
static EventGroupHandle_t s_wifi_event_group;
static esp_mqtt_client_handle_t mqtt_client = NULL;

struct traffic_light
{
    int red_gpio;
    int yellow_gpio;
    int green_gpio;
    const char *mqtt_topic;
};

struct traffic_light traffic_light1 = {
    .red_gpio = GPIO_NUM_32,
    .yellow_gpio = GPIO_NUM_33,
    .green_gpio = GPIO_NUM_25,
    .mqtt_topic = "traffic/traffic_light1",
};
struct traffic_light traffic_light2 = {
    .red_gpio = GPIO_NUM_26,
    .yellow_gpio = GPIO_NUM_27,
    .green_gpio = GPIO_NUM_14,
    .mqtt_topic = "traffic/traffic_light2",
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

void set_traffic_light_color(struct traffic_light *l, int red, int yellow, int green, const char *color_str)
{
    gpio_set_level(l->red_gpio, red);
    gpio_set_level(l->yellow_gpio, yellow);
    gpio_set_level(l->green_gpio, green);

    if (mqtt_client != NULL)
    {
        esp_mqtt_client_publish(mqtt_client, l->mqtt_topic, color_str, 0, 1, 0);
    }
}

void app_main(void)
{
    // initialize NVS (required for Wi-Fi)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // connect to Wi-Fi and start MQTT
    wifi_init_sta();
    mqtt_app_start();

    setup_light_gpios(&traffic_light1);
    setup_light_gpios(&traffic_light2);

    while (1)
    {
        ESP_LOGI(TAG, "Both lights: GREEN");
        set_traffic_light_color(&traffic_light1, 0, 0, 1, "GREEN");
        set_traffic_light_color(&traffic_light2, 0, 0, 1, "GREEN");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        ESP_LOGI(TAG, "Both lights: YELLOW");
        set_traffic_light_color(&traffic_light1, 0, 1, 0, "YELLOW");
        set_traffic_light_color(&traffic_light2, 0, 1, 0, "YELLOW");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS / 2));

        ESP_LOGI(TAG, "Both lights: RED");
        set_traffic_light_color(&traffic_light1, 1, 0, 0, "RED");
        set_traffic_light_color(&traffic_light2, 1, 0, 0, "RED");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));
    }
}