#ifndef CAM_H
#define CAM_H 

/******************************************included libraries********************************************************/

#include <stdio.h>
#include <esp_system.h>
#include <nvs_flash.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/sdmmc_host.h"
#include "driver/sdmmc_defs.h"
#include "sdmmc_cmd.h"
#include "esp_vfs_fat.h"

#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"

#include "esp_log.h"
#include <time.h>
#include "sys/stat.h"
#include "sys/types.h"
#include "unistd.h"

#include "wifi.h"
#include "webpage.h"

/******************************************included libraries********************************************************/


/*********************************Camera pin and config values defined*******************************/

#define CAM_PIN_PWDN    32
#define CAM_PIN_RESET   -1 //software reset will be performed
#define CAM_PIN_XCLK    0
#define CAM_PIN_SIOD    26
#define CAM_PIN_SIOC    27

#define CAM_PIN_D7      35
#define CAM_PIN_D6      34
#define CAM_PIN_D5      39
#define CAM_PIN_D4      36
#define CAM_PIN_D3      21
#define CAM_PIN_D2      19
#define CAM_PIN_D1      18
#define CAM_PIN_D0       5
#define CAM_PIN_VSYNC   25
#define CAM_PIN_HREF    23
#define CAM_PIN_PCLK    22

#define CONFIG_XCLK_FREQ 20000000 
#define CONFIG_OV2640_SUPPORT 1

/*********************************End of Camera pin and config values defined*******************************/


/*************************************Other user definitions**************************************************************************************/

#define MAX_JPEG_SIZE (400*1024)
#define CAMERA_TASK_STACK_SIZE (24 * 1024)

#define BUTTON_PIN 0

#define DEBOUNCE_TIME (200*1000) //debounce time for button signal

/*************************************End of user definitions**************************************************************************************/


/*******************************************Structures******************************************************************************************/
 
typedef enum{
    WRITE = 0,
    EXTRA = 1,
    NO_CANDIDATE = -1,
}candidate_t; //a candidate is a buffer that is free to be written to
//candidate_t: either write buffer or extra buffer is a candidate else, there is no candidate

typedef enum {
 FREE,
 WRITING,
 READ,
}STATE; //state of a buffer. If it is free or it is currently being written to 
//or http is reading from it 

typedef struct {
    uint8_t *jpeg; //pointer to an array that carries jpeg data
    size_t jpeg_size; //size of the image
    STATE state; //state of the buffer. free or read or writing
}jpeg_buffer_t; 


/*******************************************End of Structures******************************************************************************************/


/***********************************Global variables shared between file**********************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************/

extern jpeg_buffer_t *read_handle; //pointer to the buffer http would read data from

extern SemaphoreHandle_t buffer_mutex; //Lock to protect content of a buffer while in use 
//and the state of the buffer

/***********************************End of Global variables shared between file**********************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************************/

/************************************Function Declaration******************************************************************************************************************************************************************************************************************************************************************************************/

esp_err_t esp32_cam_init(void);
void camera_handler(void *arg);
void button_isr_handler (void* arg);
esp_err_t button_handler(void);
esp_err_t sdcard_init(void);

/************************************End of Function Declaration******************************************************************************************************************************************************************************************************************************************************************************************/
#endif