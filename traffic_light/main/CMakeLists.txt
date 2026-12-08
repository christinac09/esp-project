idf_component_register(SRCS "main.c" "wifi.c"
                    INCLUDE_DIRS "."
                    REQUIRES esp_driver_gpio esp_wifi nvs_flash esp_netif mqtt esp_event freertos log)
