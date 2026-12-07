(from google classroom)

Remember we need to also update Cmakelists to include any wifi files
We must also install the MQTT component package Keep in mind you must use the ESP terminal not the vscode terminal:

In VS Code, press Ctrl+Shift+P and run ESP-IDF: Open ESP-IDF Terminal.
Or open ESP-IDF PowerShell from the Windows Start menu, then cd into your project directory. Mine was F:\Repos\ESP32-Day1\hello_world
Run idf.py add-dependency espressif/mqtt.

```powershell
idf.py add-dependency espressif/mqtt
```

NOTE: You may need to run a clean build afterwards.

The source for the following this information can be found here:
MQTT in ESP32
https://docs.espressif.com/projects/esp-mqtt/en/latest/esp32/

```c
#include "nvs_flash.h"   // saved-settings storage (Wi-Fi needs it)
#include "esp_log.h"     // printing messages to the serial monitor
#include "mqtt_client.h" // the MQTT library
#include "wifi.h"        // our own Wi-Fi file

#define BROKER_URI "mqtt://100.101.78.183:1883" // CHANGE to your computer's IP
// mqtt://       = the protocol to speak
// 192.168.1.50  = where the broker lives (your computer's IP, not "localhost")
// 1883          = the port, MQTT's usual door number
#define TOPIC "hello" // the channel name the message is sent to

static const char *TAG = "hello_mqtt"; // label printed in front of our log messages

// The library calls this function whenever something happens with MQTT.
// You never call it yourself. You hand it to the library in app_main().
static void mqtt_event_handler(void *arg,             // extra data you registered (we passed NULL, so unused)
                               esp_event_base_t base, // which family of event this is (unused)
                               int32_t event_id,      // WHAT happened, e.g. MQTT_EVENT_CONNECTED
                               void *event_data)      // pointer to a package of details about the event
{
    // Open the details package. For MQTT events it holds the client, topic, data, etc.
    esp_mqtt_event_handle_t event = event_data;

    if (event_id == MQTT_EVENT_CONNECTED) // true when the broker has accepted our connection
    {
        // ESP_LOGI(tag, text): print an info line to the serial monitor
        //   tag  = label shown before the message
        //   text = what to print
        ESP_LOGI(TAG, "Connected to broker");

        // esp_mqtt_client_publish(client, topic, data, len, qos, retain): send a message
        //   event->client = which MQTT client sends it (-> means "look inside the package")
        //   TOPIC         = the channel to send it to
        //   "hello world" = the message text
        //   0             = length; 0 means "count the characters for me"
        //   1             = QoS: the broker must confirm it received the message
        //                   (0 = send once, no check; 2 = exactly once)
        //   0             = retain: 0 means the broker does not store the message
        //                   for listeners who connect later; 1 means it keeps the last one
        esp_mqtt_client_publish(event->client, TOPIC, "hello world", 0, 1, 0);
        ESP_LOGI(TAG, "Sent: hello world");
    }
}

void app_main(void) // the ESP32 starts running here
{
    // nvs_flash_init(): set up the small saved-memory area that Wi-Fi uses. Takes no parameters.
    // ESP_ERROR_CHECK(...): if the call inside fails, print the error and restart.
    ESP_ERROR_CHECK(nvs_flash_init());

    // wifi_init_sta(): our function from wifi.c. No parameters.
    // It connects to Wi-Fi and waits here until the ESP32 has an IP address.
    wifi_init_sta();

    // A struct is a form with named boxes. We fill in only the broker address;
    // every box we skip gets a default value.
    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = BROKER_URI,
    };

    // esp_mqtt_client_init(config): create the MQTT client. It does NOT connect yet.
    //   &cfg = the address of our filled-in form
    // Returns a handle (a ticket number) that we pass to every other MQTT function.
    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&cfg);

    // esp_mqtt_client_register_event(client, event, handler, handler_arg):
    // tell the library which function to call when something happens.
    //   client             = our client from above
    //   ESP_EVENT_ANY_ID   = listen for ALL MQTT events (or name one, e.g. MQTT_EVENT_CONNECTED)
    //   mqtt_event_handler = the function to call (no parentheses: we hand over the function itself)
    //   NULL               = no extra data to pass to the handler
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);

    // esp_mqtt_client_start(client): start connecting to the broker in the background.
    // It returns right away. When the broker answers, the library calls mqtt_event_handler
    // with MQTT_EVENT_CONNECTED, and that is when the message gets sent.
    esp_mqtt_client_start(client);
}

```
