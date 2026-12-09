#include "webpage.h"

const static char *TAG = "ESP CAM Web Page";
TaskHandle_t http_task_handle;

const char *STREAM_TYPE = "multipart/x-mixed-replace;boundary=" BOUNDARY_SEPERATOR;
const char *STREAM_BOUNDARY = "\r\n--" BOUNDARY_SEPERATOR "\r\n";
const char *STREAM_CONTENT = "Content-Type:image/jpeg\r\nContent-Length:%u\r\n\r\n";


esp_err_t http_stream_handler(httpd_req_t *req){

    //ESP_LOGI(TAG, "HTTP handler entered");

    http_task_handle = xTaskGetCurrentTaskHandle();

    
    esp_err_t err_msg = ESP_OK;
    
    char stream_content_buf[64]; //buffer for the header part that carries the stream content
    static int64_t last_frame=0; //time last_frame was sent

    if(!last_frame){
        last_frame = esp_timer_get_time();
    }

    err_msg = httpd_resp_set_type(req, STREAM_TYPE);
    if(err_msg != ESP_OK){
        return err_msg;
    }
 while(true){

    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    
    //ESP_LOGI(TAG,"Waiting for mutex");
    xSemaphoreTake(buffer_mutex,portMAX_DELAY); //take mutex to protect buffer while sending http 
    //data
    
    //ESP_LOGI(TAG,"Mutex acquired");
    
    jpeg_buffer_t *current_read = read_handle; //assign read buffer to a new pointer
    //ESP_LOGI(TAG, "Buffer copy successful");

    if (current_read == NULL || current_read->jpeg == NULL || current_read->jpeg_size == 0) {
    ESP_LOGW(TAG, "No valid JPEG frame available for streaming");
    xSemaphoreGive(buffer_mutex);
    continue;
    }

    if(err_msg == ESP_OK){
        err_msg = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
        
    } 
    if(err_msg != ESP_OK){
        xSemaphoreGive(buffer_mutex);
        break;
    }


    if(err_msg == ESP_OK){
        //ESP_LOGI(TAG,"Stream boundary sent");
        size_t hlen = snprintf((char*)stream_content_buf, 64, STREAM_CONTENT, current_read->jpeg_size);
        err_msg = httpd_resp_send_chunk(req, (const char *)stream_content_buf, hlen);
    }
     if(err_msg != ESP_OK){
        xSemaphoreGive(buffer_mutex);
        break;
    }


    if(err_msg == ESP_OK){
        //ESP_LOGI(TAG,"Stream content sent");
        err_msg = httpd_resp_send_chunk(req, (const char*)current_read->jpeg, current_read->jpeg_size);
    }
     if(err_msg != ESP_OK){
        xSemaphoreGive(buffer_mutex);
        break;
    }

    current_read->state = FREE;
    current_read->jpeg_size = 0;

    xSemaphoreGive(buffer_mutex);

    //ESP_LOGI(TAG,"jpeg data sent");

    //** int64_t fr_end = esp_timer_get_time();
    //** int64_t frame_time = fr_end - last_frame;
    //** last_frame = fr_end;
    //** float fps = 1000000.0f / frame_time;
    //ESP_LOGI(TAG, "MJPG: %uKB %ums (%.1ffps)", (uint32_t)(current_read->jpeg_size/1024),(uint32_t)(frame_time / 1000),fps);
 
   
}

last_frame = 0;
return err_msg;

}

httpd_uri_t uri_get = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = http_stream_handler,
    .user_ctx = NULL
};

httpd_handle_t stream_httpd;
httpd_handle_t setup_server(void){
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    stream_httpd = NULL;

    if(httpd_start(&stream_httpd, &config)==ESP_OK){
        httpd_register_uri_handler(stream_httpd, &uri_get);
    }

    //ESP_LOGI(TAG,"Server setup successful");
    return stream_httpd;
}



