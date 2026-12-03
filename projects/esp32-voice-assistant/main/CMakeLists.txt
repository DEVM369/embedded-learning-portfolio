idf_component_register(SRCS "main.c" "board_audio.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_i2s esp_driver_i2c esp_wifi esp_event
                                     esp_netif esp_http_client nvs_flash esp_timer)
