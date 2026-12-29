#ifndef LED_LOGIC_H
#define LED_LOGIC_H

#include <stdint.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_err.h"
#include "camera.h"

/**
 * @brief Number of diodes used on vertical edges of TV
 */
#define VERTICAL_DIODES 13

/**
 * @brief Number of diodes used on horizontal edges of TV
 */
#define HORIZONTAL_DIODES 20


/**
 * @brief Number of vertical samples in one zone
 */
#define SAMPLES_VERTICAL 3

/**
 * @brief Number of horizontal samples in one zone
 */
#define SAMPLES_HORIZONTAL 4

/**
 * @brief Number of samples in one zone
 */
#define SAMPLES_PER_ZONE (SAMPLES_VERTICAL * SAMPLES_HORIZONTAL)

/**
 * @brief Number of zones in system
 */
#define ZONES_NUMBER (VERTICAL_DIODES*2 + HORIZONTAL_DIODES*2)


/**
 * @brief Number of horizontal sampling points
 */
#define LED_POINTS_X (HORIZONTAL_DIODES * SAMPLES_HORIZONTAL)
/**
 * @brief Number of vertical sampling points
 */
#define LED_POINTS_Y (VERTICAL_DIODES * SAMPLES_VERTICAL)

/**
 * @brief Structure for all samples coordinates 
 */
typedef struct
{
    // [0] - X
    // [1] - Y
    uint16_t bottom[LED_POINTS_X][SAMPLES_VERTICAL][2]; 
    uint16_t right[LED_POINTS_Y][SAMPLES_HORIZONTAL][2];
    uint16_t top[LED_POINTS_X][SAMPLES_VERTICAL][2]; 
    uint16_t left[LED_POINTS_Y][SAMPLES_HORIZONTAL][2]; 
} zones_map;

/**
 * @brief Structure for frame buffer offsets per zone
 */
typedef struct
{
    uint32_t offsets[SAMPLES_PER_ZONE];
} led_zone_lut;

/**
 * @brief Structure for all frame buffer offsets 
 */
typedef struct
{
    led_zone_lut zones[ZONES_NUMBER];
} led_lut;

/**
 * @brief Structure for R, G, B, values
 */
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_struct;


/**
 * @brief Struct for outcome R, G, B values for all zones
 */
typedef struct
{
    rgb_struct rgb[ZONES_NUMBER];
} output_rgb_struct;

/**
 * @brief Matrix determinant calculation
 * @param a, b, c, d matrix coefficients
 * @return Matrix determinant
 */
float calculate_determinant(float a, float b, float c, float d);

/**
 * @brief Sampling map calculation
 * Function reads markers positions and calculates map immune to image parallax.
 * @param points_map pointer to structure with calculated map points
 * @return 
 *       ESP_OK: operation successful
 *       ESP_FAIL: error while reading file with markers positions or while calculating determinant
 */
esp_err_t calculate_map(zones_map *points_map);

/**
 * @brief Lut calculation based on map
 * Function creates LUT with sampling points offsets
 * @param points_map pointer with sampling points map
 * @param out_lut pointer to LUT with camera buffer offsets
 * @return
 *      ESP_OK: operation successful
 *      ESP_ERR_INVALID_ARG: param structures do not exist
 */
esp_err_t calculate_lut(zones_map *points_map, led_lut *out_lut);

/**
 * @brief Calculate and filter colour
 * It calculates colour from samples and filters them with previous outcomes (EMA filter)
 * @param out_lut pointer to LUT with camera buffer offsets
 * @param fb pointer to camera frame buffer
 * @param results pointer to structure with R, G, B values calculated for all zones
 * @return
        ESP_OK: Operation successful
 */
esp_err_t calculate_colours (led_lut *out_lut, camera_fb_t* fb, output_rgb_struct *results);

#endif // LED_LOGIC_H