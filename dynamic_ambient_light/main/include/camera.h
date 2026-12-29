#ifndef CAMERA_H
#define CAMERA_H

#include "esp_err.h"
#include "esp_camera.h"
#include "sensor.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Definition of pin needed for camera usage
 */
#define PWDN_GPIO_NUM -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 15
#define SIOD_GPIO_NUM 4
#define SIOC_GPIO_NUM 5
#define Y9_GPIO_NUM 16
#define Y8_GPIO_NUM 17
#define Y7_GPIO_NUM 18
#define Y6_GPIO_NUM 12
#define Y5_GPIO_NUM 10
#define Y4_GPIO_NUM 8
#define Y3_GPIO_NUM 9
#define Y2_GPIO_NUM 11
#define VSYNC_GPIO_NUM 6
#define HREF_GPIO_NUM 7
#define PCLK_GPIO_NUM 13

// #define ZONES_NUMBER (VERTICAL_DIODES*2 + HORIZONTAL_DIODES*2)

/**
 * @brief Definition of camera resolution
 */
#define FRAME_RESOLUTION FRAMESIZE_QVGA

extern bool init_RGB565;
extern bool init_jpeg;
extern framesize_t framesize;

/**
 * @brief Semaphore and mutex creation
 */
void camera_manager_init(void);

/**
 * @brief Semaphore acquisition
 * Function is used to acquire semaphore by other function
 * @param timeout_ms Maximum time (in miliseconds) to wait for semaphore
  * @return
 *      true if semaphore is taken succesfully
 *      false if semaphore is busy
 */
bool camera_acquire(uint32_t timeout_ms);

/**
 * @brief Stop of camera usage
 * Function deinitializes camera and clears state flags and releases semaphore
 */
void camera_release(void);

/**
 * @brief Function applying saved camera settings
 * It apply settings (whitebal, ae_level, brightness, contrast, saturation)
 * based on data in file "/web/cam_settings.json". If it's empty or if error while reading it,
 * sensor settings are left unchanged.
 */
void apply_saved_camera_settings(void);

/**
 * @brief Camera settings change without need of semaphore
 * It changes particular settings without need of deinitialization.
 * @param wb whitebalance on/off
 * @param ae exposure
 * @param br brightness
 * @param co contrast
 * @param sa saturation
 
 * @return
 *      ESP_OK: Operation successful
 *      ESP_ERR_INVALID_STATE: fail
 */
esp_err_t camera_apply_settings_live(int wb, int ae, int br, int co, int sa);

/**
 * @brief Camera JPEG mode initialization
 * Function initializes camera and sets the frame format to JPEG
 * @return
 *      ESP_OK: Operation successful
 *      Error code from the driver if operation fails
 */
esp_err_t init_camera_jpeg(void);

/**
 * @brief Camera RGB565 mode initialization
 * Function initializes camera and sets the frame format to RGB565
   @return
 *      ESP_OK: Operation successful
 *      Error code from the driver if operation fails
 */
esp_err_t init_camera_RGB565(void);

#endif // CAMERA_H