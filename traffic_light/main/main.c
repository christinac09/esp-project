#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

// blink code
/* #define BLINK_GPIO GPIO_NUM_32
#define BLINK_Period_MS 1000

static const char *TAG = "blink";

void app_main(void)
{
    gpio_reset_pin(BLINK_GPIO);
    ESP_ERROR_CHECK(gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT));
    uint32_t level = 0;

    while (1)
    {
        ESP_LOGI(TAG, "Turning the LED %s!", level == 0 ? "ON" : "OFF");
        gpio_set_level(BLINK_GPIO, level);
        level = !level;
        vTaskDelay(pdMS_TO_TICKS(BLINK_Period_MS));
    }
} */

// traffic light code
#define TRAFFIC_LIGHT_PERIOD_MS 2000
// make a struct for traffic light
struct traffic_light
{
    int red_gpio;
    int yellow_gpio;
    int green_gpio;
};

struct traffic_light traffic_light1 = {
    .red_gpio = GPIO_NUM_32,
    .yellow_gpio = GPIO_NUM_33,
    .green_gpio = GPIO_NUM_25,
};
struct traffic_light traffic_light2 = {
    .red_gpio = GPIO_NUM_27,
    .yellow_gpio = GPIO_NUM_14,
    .green_gpio = GPIO_NUM_25,
};

static char const *TAG = "traffic_light";

void app_main(void)
{
    gpio_reset_pin(traffic_light1.red_gpio);
    gpio_reset_pin(traffic_light1.yellow_gpio);
    gpio_reset_pin(traffic_light1.green_gpio);

    ESP_ERROR_CHECK(gpio_set_direction(traffic_light1.red_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(traffic_light1.yellow_gpio, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(traffic_light1.green_gpio, GPIO_MODE_OUTPUT));

    while (1)
    { // infinite loop
        ESP_LOGI(TAG, "Red on");
        gpio_set_level(traffic_light1.red_gpio, 1);
        gpio_set_level(traffic_light1.yellow_gpio, 0);
        gpio_set_level(traffic_light1.green_gpio, 0);
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        ESP_LOGI(TAG, "Green on");
        gpio_set_level(traffic_light1.red_gpio, 0);
        gpio_set_level(traffic_light1.yellow_gpio, 0);
        gpio_set_level(traffic_light1.green_gpio, 1);
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));

        ESP_LOGI(TAG, "Yellow on");
        gpio_set_level(traffic_light1.red_gpio, 0);
        gpio_set_level(traffic_light1.yellow_gpio, 1);
        gpio_set_level(traffic_light1.green_gpio, 0);
        vTaskDelay(pdMS_TO_TICKS(TRAFFIC_LIGHT_PERIOD_MS));
    }
}

// switch cases