#include "wifi.h"

//** static const char *TAG ="Wifi softAP";

const char *get_ssid(void){
    return ESP_WIFI_SSID;
}

int number_connected_devices(void){
    wifi_sta_list_t sta_list;
    esp_wifi_ap_get_sta_list(&sta_list);
    int num_connected_devices = sta_list.num;
    return num_connected_devices;
}


void wifi_init(void){
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&config));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
}



static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data){
    if (event_id==WIFI_EVENT_AP_STACONNECTED){
        wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *)event_data;
        //ESP_LOGI(TAG, "Station: %02x:%02x:%02x:%02x:%02x:%02x joined. AID= %d",
                 //event->mac[0], event->mac[1], event->mac[2], event->mac[3], event->mac[4], event->mac[5], event->aid);
    }
    else if(event_id==WIFI_EVENT_AP_STADISCONNECTED){
        wifi_event_ap_stadisconnected_t *event= (wifi_event_ap_stadisconnected_t *) event_data;
        //ESP_LOGI(TAG, "Station: %02x:%02x:%02x:%02x:%02x:%02x disconnected. AID= %d",
                 //event->mac[0], event->mac[1], event->mac[2], event->mac[3], event->mac[4], event->mac[5], event->aid);
    }
}

esp_err_t wifi_init_softap(void){
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,ESP_EVENT_ANY_ID, &wifi_event_handler,NULL,NULL));

    wifi_config_t wifi_config ={
        .ap ={
            .ssid = ESP_WIFI_SSID,
            .ssid_len= strlen(ESP_WIFI_SSID),
            .channel =ESP_WIFI_CHANNEL,
            .password =ESP_WIFI_PASSWORD,
            .max_connection = ESP_MAX_CONNECTIONS,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };
    if (strlen(ESP_WIFI_PASSWORD)==0){
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    wifi_init();

    /* Apply the WiFi AP configuration and start WiFi */
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    //ESP_LOGI(TAG, "Wifi_init_softap finished.\n\tSSID:%s\n\tPassword:%s\n\tChannel:%d",
    //ESP_WIFI_SSID,ESP_WIFI_PASSWORD,ESP_WIFI_CHANNEL);
    return ESP_OK;
}

void wifi_stop(void){

    esp_err_t wifi_off_status = esp_wifi_stop();

    if (wifi_off_status == ESP_OK){
        //ESP_LOGI(TAG, "Wifi turned off");
    }
    else{
        //ESP_LOGE(TAG, "Could not turn off wifi");
        return;
    }
   
}

esp_err_t wifi_start(void){
    esp_err_t wifi_on_status= wifi_init_softap();

    if(wifi_on_status == ESP_OK){
        //ESP_LOGI(TAG, "Wi_fi turned on successully");
    }
    else{
        //ESP_LOGE(TAG, "Could not turn on wifi");
        esp_err_to_name(wifi_on_status);
        return ESP_FAIL;
    }

    return ESP_OK;
}