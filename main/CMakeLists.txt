idf_component_register(SRCS "cam.c" "webpage.c" "wifi.c" "main.c"
                    INCLUDE_DIRS "."
                    REQUIRES freertos
                    nvs_flash
                    esp_system
                    esp_driver_gpio
                    esp_driver_sdmmc
                    fatfs
                    sdmmc
                    esp_http_server
                    esp_wifi
                    vfs
                    esp_timer
            
                    )
