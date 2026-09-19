idf_component_register(SRCS "public_ip_logger_main.c"
                    INCLUDE_DIRS ""
                    PRIV_REQUIRES esp_wifi esp_netif esp_event nvs_flash esp_http_client spiffs)
