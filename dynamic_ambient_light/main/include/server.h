#ifndef SERVER_H
#define SERVER_H

#include <string.h>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_http_server.h"
#include "camera.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include <stdint.h>
#include <stdio.h>
#include "esp_event_base.h"
#include "led_logic.h"

/**
 * @brief String used as frame boundary identifier
 */

#define PART_BOUNDARY "This_is_boudry_of_frame"

extern volatile bool lights_on;
extern volatile bool is_streaming;

/**
 * @brief Ambient light task definition
 * It calculates colours and passes outcome to Wi-Fi driver to be sent.
 * At the end of task camera is released and ambient_light_running flag is set to 0
 * @param pvParameters unused
 */
void ambient_light_task (void *pvParameters);

/**
 * @brief HTTP GET handler for LittleFS file
 * Function maps browser address to LittleFS address, detects file type and sends it.
 * @param req pointer to HTTP request structure
 * @return
 *      ESP_OK: file was sent successully
 *      ESP_FAIL: file does not exist or error while sending it
 */
esp_err_t file_server_get_handler(httpd_req_t *req);

/**
 * @brief Send LED colour acquired from browser
 * Function reads packets with R, G, B values and puts them into Wi-Fi driver queue
 * @param req Pointer to HTTP request
 * @return
 *      ESP_OK: operation successful
 *      ESP_FAIL: error while reading data from HTTP request
 */
esp_err_t set_colour_handler(httpd_req_t *req);

/**
 * @brief HTTP GET handler for streaming camera frames
 * Function disables ambient light, switches camera mode to JPEG
 * and streams frames.
 * @param req Pointer to HTTP request
 * @return
 *      ESP_OK: proper termination of stream
 *      error code on failure
 */
esp_err_t stream_get_handler(httpd_req_t *req);

/**
 * @brief Definition and start of HTTP servers
 * Function initializes and starts HTTP servers for MJPEG stream and other HTTP requests.
 */
esp_err_t start_webserver(void);

#endif // SERVER_H