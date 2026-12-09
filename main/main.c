#include "main.h"

//** const static char *TAG = "main.c";

void blink_led(int blink_times){
   
    for(int i=1;i<=blink_times;i++){

        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(1000));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(1000));  
      }
}



void app_main(void)
{
 esp_err_t nvs_err_msg = nvs_flash_init();
 //** heap_caps_check_integrity_all(true);
 if (nvs_err_msg == ESP_ERR_NVS_NO_FREE_PAGES || nvs_err_msg == ESP_ERR_NVS_NEW_VERSION_FOUND){
    ESP_ERROR_CHECK(nvs_flash_erase());
    ESP_ERROR_CHECK(nvs_flash_init());
 }

esp_log_level_set("cam_hal", ESP_LOG_NONE);
esp_log_level_set("camera", ESP_LOG_NONE);


esp_err_t led_conf_msg = led_conf();
//** heap_caps_check_integrity_all(true);
//ESP_LOGI(TAG,"LED CONFIG: ",led_conf_msg);


esp_err_t wifi_stat = wifi_start();
//** heap_caps_check_integrity_all(true);
 if(wifi_stat == ESP_OK){
   blink_led(1);
 }


esp_err_t app_cam_err_msg = esp32_cam_init();
//**heap_caps_check_integrity_all(true);
//** if(app_cam_err_msg != ESP_OK){
//**    printf("Err:camera initialization failed\nError message: %s\n", esp_err_to_name(app_cam_err_msg));
//** }
 if(app_cam_err_msg == ESP_OK){
   blink_led(1);
 }

esp_err_t button_msg = button_handler();
//** heap_caps_check_integrity_all(true);
 if (button_msg == ESP_OK){
  blink_led(1);
 }

setup_server();
//** heap_caps_check_integrity_all(true);
 if (stream_httpd != NULL){
    blink_led(1);
}

esp_err_t sdcard_msg = sdcard_init();
//** heap_caps_check_integrity_all(true);
 if(sdcard_msg == ESP_OK){
   blink_led(1);
 }



}

