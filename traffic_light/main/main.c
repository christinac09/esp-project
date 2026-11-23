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

#define RED_GPIO GPIO_NUM_32 // these numbers are the GPIO pins on the ESP32 that are connected to the traffic light LEDs
#define YELLOW_GPIO GPIO_NUM_33
#define GREEN_GPIO GPIO_NUM_25
#define TRAFFIC_LIGHT_PERIOD_MS 2000
// make a struct for traffic light
static char const *TAG = "traffic_light";

void app_main(void)
{
    gpio_reset_pin(RED_GPIO);
    gpio_reset_pin(YELLOW_GPIO);
    gpio_reset_pin(GREEN_GPIO);

    ESP_ERROR_CHECK(gpio_set_direction(RED_GPIO, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(YELLOW_GPIO, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(GREEN_GPIO, GPIO_MODE_OUTPUT));

    uint32_t red_level = 0; // initial state of the red light is off
    uint32_t yellow_level = 0;
    uint32_t green_level = 0;

    while (1)
    { // infinite loop
        // ESP_LOGI(TAG, )
        gpio_set_level(RED_GPIO, red_level);
        gpio_set_level(YELLOW_GPIO, yellow_level);
        gpio_set_level(GREEN_GPIO, green_level);

        red_level = 1; // turn on red

        vTask
    }
}