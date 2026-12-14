#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "wifi.h"

#define TRAFFIC_LIGHT_PERIOD_MS 2000

static const char *TAG = "traffic_mqtt";
static esp_mqtt_client_handle_t mqtt_client = NULL; // global handle for the MQTT client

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

// called whenever smth happens w mqtt
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    if (event_id == MQTT_EVENT_CONNECTED) // true when the broker accepts connection
    {
        ESP_LOGI(TAG, "Connected to MQTT broker successfully.");
    }
    else if (event_id == MQTT_EVENT_DISCONNECTED)
    {
        ESP_LOGI(TAG, "Disconnected from MQTT broker.");
    }
}

// resets gpio pins to default state & sets direction to output
void setup_light_gpios(struct traffic_light *l)
{
    gpio_reset_pin(l->red_gpio);
    gpio_reset_pin(l->yellow_gpio);
    gpio_reset_pin(l->green_gpio);
    ESP_ERROR_CHECK(gpio_set_direction(l->red_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(l->yellow_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(l->green_gpio, GPIO_MODE_OUTPUT));
}

// setting light colors & publishing MQTT status
void set_traffic_light_color(struct traffic_light *l, int red, int yellow, int green, const char *color_str)
{
    // set physical hardware pins
    gpio_set_level(l->red_gpio, red);
    gpio_set_level(l->yellow_gpio, yellow);
    gpio_set_level(l->green_gpio, green);

    // publish color state to the MQTT broker if the client is active
    if (mqtt_client != NULL)
    {
        esp_mqtt_client_publish(mqtt_client, l->mqtt_topic, color_str, 0, 1, 0);
    }
}

void app_main(void) // esp32 starts running here
{
    ESP_ERROR_CHECK(nvs_flash_init()); // sets up small saved-memory area required by wifi

    wifi_init_sta(); // connects to wifi and waits until theres an ip address assigned to the ESP32

    setup_light_gpios(&traffic_light1);
    setup_light_gpios(&traffic_light2);

    esp_mqtt_client_config_t mqtt_cfg = {
        // mqtt client configuration
        .broker.address.uri = BROKER_URI,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg); // initialize mqtt client instance

    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL); // register event handler to listen for mqtt events (connect, disconnect, etc.)

    esp_mqtt_client_start(mqtt_client); // start the mqtt client, which will attempt to connect to the broker

    while (1) // infinite loop
    {
        ESP_LOGI(TAG, "Light 1: GREEN | Light 2: RED");
        set_traffic_light_color(&traffic_light1, 0, 0, 1, "GREEN");
        set_traffic_light_color(&traffic_light2, 1, 0, 0, "RED");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        ESP_LOGI(TAG, "Light 1: YELLOW | Light 2: RED");
        set_traffic_light_color(&traffic_light1, 0, 1, 0, "YELLOW");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS / 2));

        ESP_LOGI(TAG, "Light 1: RED | Light 2: GREEN");
        set_traffic_light_color(&traffic_light1, 1, 0, 0, "RED");
        set_traffic_light_color(&traffic_light2, 0, 0, 1, "GREEN");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        ESP_LOGI(TAG, "Light 1: RED | Light 2: YELLOW");
        set_traffic_light_color(&traffic_light2, 0, 1, 0, "YELLOW");
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS / 2));
    }
}