/******************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************* *****************************************************************************************************************************************/
//Initializes camera and sdcard
//Creates camera handle and button andle
//notifies http server when there is a valid picture/jpeg frame
/******************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************/

#include "cam.h"

/*Create three jpeg_buffer_t type variables and initialize their members*/
jpeg_buffer_t jpeg_buffer1 = {
    .jpeg=NULL,
    .jpeg_size=0,
    .state = FREE,
};
 
jpeg_buffer_t jpeg_buffer2 = {
    .jpeg = NULL,
    .jpeg_size=0,
    .state = FREE,
};

jpeg_buffer_t jpeg_buffer3 = {
    .jpeg = NULL,
    .jpeg_size=0,
    .state = FREE,
};

/*************************************************************************************************************************************************************************************************************************/

//** const static char *TAG = "ESP_32 Camera";

jpeg_buffer_t *write_handle = &jpeg_buffer1; //pointer to an instance that would be written to
jpeg_buffer_t *read_handle = &jpeg_buffer2; //pointer to an instance to be read from
jpeg_buffer_t *extra = &jpeg_buffer3; //extra instance for writing.Also prevents writing to a buffer that http is still reading from or yet to read from.
jpeg_buffer_t *temp; //for swaping the pointers. 
//The logic is that after writing to a buffer, you declare that buffer as read (so http can read 
//from it) and pick the extra/the next free buffer and write to it, hence the temp pointer.


TaskHandle_t camera_task_handle;
volatile bool recording = false;

SemaphoreHandle_t buffer_mutex;

static volatile int64_t last_button_press = 0; //Time the last button signal was detected

//camera configuration
camera_config_t camera_config = {
    .pin_d7=CAM_PIN_D7,                     /*!< GPIO pin for camera D7 line */
    .pin_d6 = CAM_PIN_D6,                    /*!< GPIO pin for camera D6 line */
    .pin_d5 = CAM_PIN_D5,                    /*!< GPIO pin for camera D5 line */
    .pin_d4 = CAM_PIN_D4,                    /*!< GPIO pin for camera D4 line */
    .pin_d3 = CAM_PIN_D3,                    /*!< GPIO pin for camera D3 line */
    .pin_d2 = CAM_PIN_D2,                    /*!< GPIO pin for camera D2 line */
    .pin_d1 = CAM_PIN_D1,                    /*!< GPIO pin for camera D1 line */
    .pin_d0 = CAM_PIN_D0,                    /*!< GPIO pin for camera D0 line */
    .pin_vsync = CAM_PIN_VSYNC,                 /*!< GPIO pin for camera VSYNC line */
    .pin_href  = CAM_PIN_HREF,                 /*!< GPIO pin for camera HREF line */
    .pin_pclk  = CAM_PIN_PCLK,

    .pin_pwdn = CAM_PIN_PWDN,                   /*!< GPIO pin for camera power down line */
    .pin_reset = CAM_PIN_RESET,                  /*!< GPIO pin for camera reset line */
    .pin_xclk = CAM_PIN_XCLK,

    .pin_sccb_scl = CAM_PIN_SIOC,
    .pin_sccb_sda = CAM_PIN_SIOD,

    .xclk_freq_hz = 10000000,

    .pixel_format = PIXFORMAT_JPEG,
    .ledc_channel = LEDC_CHANNEL_0,
    .ledc_timer   = LEDC_TIMER_0,

    .frame_size = FRAMESIZE_SVGA,
    .jpeg_quality = 11,
    .fb_count = 2, //frame buffer count. The number of frame buffers to be used
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY
};


//Configuration for the GPIO connected to the button
gpio_config_t button_configuration = {
    .mode = GPIO_MODE_INPUT,
    .pin_bit_mask = (1ULL << BUTTON_PIN),
    .intr_type = GPIO_INTR_NEGEDGE,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
};



static esp_err_t init_cam(void){

    esp_err_t cam_err_msg = esp_camera_init(&camera_config);
    if (cam_err_msg != ESP_OK){
        return cam_err_msg;
    }

    buffer_mutex = xSemaphoreCreateMutex();
    
    if (buffer_mutex == NULL){
        return ESP_FAIL;
    }

    return ESP_OK;
}


esp_err_t button_handler(void){

    // ESP_LOGI(TAG,"entered button handler");    
    esp_err_t button_conf_msg = gpio_config(&button_configuration);

    if (button_conf_msg != ESP_OK){
    //ESP_LOGE(TAG, "gpio_config failed");
        return button_conf_msg;
    }

    esp_err_t add_err = gpio_isr_handler_add(BUTTON_PIN, button_isr_handler, NULL);

    return add_err;
}//registers what function to call when the button is clicked


void IRAM_ATTR button_isr_handler (void* arg){

    int64_t now = esp_timer_get_time(); //Time when the first button signal in one button press is detected 

    if((now - last_button_press) < DEBOUNCE_TIME){
        return;
    }

    last_button_press = now; //after a successful button signal, update the last_button_press

    if(camera_task_handle != NULL){
    
    BaseType_t higherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(camera_task_handle, &higherPriorityTaskWoken); 
     if (higherPriorityTaskWoken){

        portYIELD_FROM_ISR();
     }

    }
}//button interrupt handler. Handles the interrupt from the button press


static esp_err_t sd_card_config(void){

    sdmmc_host_t sd_controller = SDMMC_HOST_DEFAULT(); // sdmmc controller config
    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT(); // wiring/physical slot config
    esp_vfs_fat_sdmmc_mount_config_t mount ={
        .max_files = 3,
        .format_if_mount_failed = false,
    };
    
    sdmmc_card_t *sd_card=NULL;

    esp_err_t mount_err_msg = esp_vfs_fat_sdmmc_mount("/sdcard",&sd_controller,&slot_config,&mount, &sd_card);
    if (mount_err_msg != ESP_OK){
        return mount_err_msg;
        sdmmc_card_print_info(stdout, sd_card);
    }

    sdmmc_card_print_info(stdout, sd_card);

    return ESP_OK;
}


esp_err_t esp32_cam_init(void){
    //ESP_LOGI(TAG,"Cam initialization started");
    esp_err_t cam_err = init_cam();
    if( cam_err != ESP_OK){
        return cam_err;
    }

    if((jpeg_buffer1.jpeg = heap_caps_malloc(MAX_JPEG_SIZE,MALLOC_CAP_DEFAULT)) == NULL){
        //ESP_LOGE(TAG,"Failed to allocate memory for jpeg buffer1");
        return ESP_ERR_NO_MEM;
    } //allocate storage to the jpeg_buffer1 in PSRAM
    
    if((jpeg_buffer2.jpeg = heap_caps_malloc(MAX_JPEG_SIZE,MALLOC_CAP_DEFAULT)) == NULL){
        //ESP_LOGE(TAG,"Failed to allocate memory for jpeg buffer2");
        heap_caps_free(jpeg_buffer1.jpeg); //frees previously allocated storage if buffer2 allocation fails
        jpeg_buffer1.jpeg = NULL;

        return ESP_ERR_NO_MEM;
    }

    if((jpeg_buffer3.jpeg = heap_caps_malloc(MAX_JPEG_SIZE,MALLOC_CAP_DEFAULT)) == NULL){
        //ESP_LOGE(TAG,"Failed to allocate memory for jpeg buffer3");

        heap_caps_free(jpeg_buffer1.jpeg);  
        heap_caps_free(jpeg_buffer2.jpeg);

        jpeg_buffer1.jpeg = NULL;
        jpeg_buffer2.jpeg = NULL;
        
        return ESP_ERR_NO_MEM;
    }

    if(xTaskCreate(camera_handler, "camera task", CAMERA_TASK_STACK_SIZE, NULL, 10, &camera_task_handle) != pdPASS){
        //ESP_LOGE(TAG, "Camera task was not created");
        return ESP_FAIL;
    }

    //ESP_LOGI(TAG,"Completed Cam initialization");
    return ESP_OK;
    
}

esp_err_t sdcard_init(void){
 esp_err_t sdcard_err = sd_card_config();
 //sdmmc_card_print_info();
    if(sdcard_err != ESP_OK){
        heap_caps_free(jpeg_buffer1.jpeg); //frees previuosly allocated memory if sd config fails
        heap_caps_free(jpeg_buffer2.jpeg);
        heap_caps_free(jpeg_buffer3.jpeg);

        jpeg_buffer1.jpeg = NULL; //returns the buffers to their default state if ad card init fails
        jpeg_buffer1.jpeg_size = 0;
        jpeg_buffer1.state = FREE;

        jpeg_buffer2.jpeg = NULL;
        jpeg_buffer2.jpeg_size = 0;
        jpeg_buffer2.state = FREE;

        jpeg_buffer3.jpeg = NULL;
        jpeg_buffer3.jpeg_size = 0;
        jpeg_buffer3.state = FREE;

        return sdcard_err;

    }
    //ESP_LOGI(TAG,"Sdcard initialization done");
    return ESP_OK;
}

esp_err_t open_mjpeg_file(FILE **mjpeg_file,char *file_path_and_name,int len){

	snprintf(file_path_and_name,(size_t)len,"/sdcard/ESP_CAM/videos/clip_%ld.mjpeg",(long)time(NULL));
	*mjpeg_file = fopen(file_path_and_name,"wb");
	if(*mjpeg_file==NULL){
		//ESP_LOGE(TAG,"Failed to create a file for storage");
		return ESP_FAIL;
		}
	return ESP_OK;
} //opens a file in sdcard that would carry the captured frames

esp_err_t close_mjpeg_file(FILE **mjpeg_file){

	if (*mjpeg_file != NULL){
		fclose(*mjpeg_file);
		*mjpeg_file = NULL; //sets the pointer to null wfter closing to free it for usage again
		}
	return ESP_OK;

}//close file when recording ends


void rotate_buffers(candidate_t candidate_indicator){
 
  switch(candidate_indicator){

    //swap operation that takes place if WRITE pointer was the candidate. meaning write_handle 
    //pointer is the handle that was written to

    case WRITE:
        temp = read_handle;
        read_handle = write_handle;
        write_handle = extra;
        extra = temp;
        temp = NULL;
        break;

    //swap operation that takes place if EXTRA pointer was the candidate. meaning extra 
    //pointer is the handle that was written to
    case EXTRA:
        temp = read_handle;
        read_handle = extra;
        extra = write_handle;
        write_handle = temp;
        temp = NULL;
        break;

    default:

    break;
   }

}


candidate_t check_write_candidate(jpeg_buffer_t **candidate){
    if(write_handle->state == FREE){
        *candidate = write_handle;
        return WRITE;//write chosen as candidate
    }
    else if(extra->state == FREE){
        *candidate = extra;
        return EXTRA;//extra chosen as candidate
    }
    
        return NO_CANDIDATE;
      
}

void camera_handler(void *arg){

    while(1){

    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    camera_fb_t *picture=NULL;

    FILE *mjpeg_file=NULL;
    char file_path_and_name[64];

    if(open_mjpeg_file(&mjpeg_file,file_path_and_name,64) != ESP_OK){
        continue;
    }

    recording =!recording; //sets recording to true after the button press.

    //ESP_LOGI(TAG,"Picture task has commenced!\n");

    while(recording){

    if (ulTaskNotifyTake(pdTRUE, 0)){
         recording = false; //sets recording to false on the second button press
        }
    
    picture = esp_camera_fb_get();

    if (picture == NULL){
            //ESP_LOGI(TAG, "Picture capture failed");
            continue;
        }

    if (picture == NULL || picture->buf == NULL || picture->len <= 0) {
        //ESP_LOGE(TAG, "Invalid camera frame");
        continue;
    }

    if (picture->len > MAX_JPEG_SIZE) {
        esp_camera_fb_return(picture);
        continue;
    }
    
    xSemaphoreTake(buffer_mutex,portMAX_DELAY); //Take the mutex to protect the buffer while writing
    // to it and while changing the buffer state

    //ESP_LOGI(TAG,"Camera capture succedded");

    jpeg_buffer_t *candidate = NULL;
    candidate_t candidate_indicator = check_write_candidate(&candidate);

    if (candidate_indicator == NO_CANDIDATE || candidate == NULL || candidate->jpeg == NULL) {
    //ESP_LOGE(TAG, "No valid JPEG buffer available");
    esp_camera_fb_return(picture);
    xSemaphoreGive(buffer_mutex);
    continue;
    }

    if (picture != NULL && picture->len <= MAX_JPEG_SIZE && candidate != NULL){
            candidate->state = WRITING;
            memcpy(candidate->jpeg, picture->buf, (size_t)picture->len); // copy the original camera
            // buffer to one of the defined buffers so it is accessible to http

            candidate->jpeg_size = (size_t)picture->len;

            //ESP_LOGI(TAG,"Memory copy successful");

            rotate_buffers(candidate_indicator);
            read_handle->state = READ;

          //ESP_LOGI(TAG,"Buffer handlers rotate successful");

    if (http_task_handle != NULL) {
                xTaskNotifyGive(http_task_handle); //notify http handle that a valid picture frame 
                //is available after the memory copy operation
        }
    
    }
   xSemaphoreGive(buffer_mutex);

        size_t written = fwrite(picture->buf, 1, picture->len, mjpeg_file);
        //**  if (written != picture->len){
        //     ESP_LOGE(TAG, "Image write incomplete");
        //** }
        //ESP_LOGI(TAG,"Image wrtten to sdcard successful");

         esp_camera_fb_return(picture);

    }
        close_mjpeg_file(&mjpeg_file);
        //ESP_LOGI(TAG,"Picture task has stopped");

    }
}


   
