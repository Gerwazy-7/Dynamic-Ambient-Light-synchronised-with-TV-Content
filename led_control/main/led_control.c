#include <stdio.h>
#include <string.h>
#include <math.h>
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "led_strip.h"

/**
 * @brief GPIO pin used for diodes steering
 */
#define LED_STRIP_GPIO 4

/**
 * @brief Number of diodes on TV horizontal edge
 */
#define HORIZONTAL_DIODES 20

/**
 * @brief Number of diodes on TV vertical edge
 */
#define VERTICAL_DIODES 13

/**
 * @brief definition of NATURAL WHITE - white diode hue 
 */
#define RW 255
#define GW 160
#define BW 140

/**
 * @brief Number of sampling zones
 */
#define ZONES_NUMBER (VERTICAL_DIODES * 2 + HORIZONTAL_DIODES * 2)

/**
 * @brief Struct used to store R, G, B channels data
 */
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_struct;

/**
 * @brief Definition for structure with R, G, B values for all zones received through ESP-NOW
 */
typedef struct
{
    rgb_struct rgb[ZONES_NUMBER];
} output_rgb_struct;

/**
 * @brief Struct used to store R, G, B, W channels data
 */
typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t w;
} rgbw_struct;

static led_strip_handle_t led_strip;

static const char *TAG = "ESP-NOW RX";

// function based on https://github.com/BertanT/Arduino-RGBWConverter/blob/main/src/RGBWConverter.cpp
/**
 * @brief RGB to RGBW conversion
 * function based on https://github.com/BertanT/Arduino-RGBWConverter/blob/main/src/RGBWConverter.cpp
 * license to code from link:
 * MIT License
    Copyright (c) 2021 M. Bertan Tarakçıoğlu

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.
 */
static rgbw_struct rgb_to_rgbw(const rgb_struct *rgb_values)
{  
    rgbw_struct output;
    float wRed = rgb_values->r * (255.0f / RW);
    float wGreen = rgb_values->g * (255.0f / GW);
    float wBlue = rgb_values->b * (255.0f / BW);

    float wMin = wRed;
    if (wGreen < wMin)
    {
        wMin = wGreen;
    }
    if (wBlue < wMin)
    {
        wMin = wBlue;
    }

    if (wMin > 255.0f)
    {
        wMin = 255.0f;
    }
    else if (wMin < 0.0f)
    {
        wMin = 0.0f;
    }

    int r = (int)roundf(rgb_values->r - wMin * (RW / 255.0f));
    int g = (int)roundf(rgb_values->g - wMin * (GW / 255.0f));
    int b = (int)roundf(rgb_values->b - wMin * (BW / 255.0f));

    output.r = (r < 0) ? 0 : (r > 255 ? 255 : (uint8_t)r);
    output.g = (g < 0) ? 0 : (g > 255 ? 255 : (uint8_t)g);
    output.b = (b < 0) ? 0 : (b > 255 ? 255 : (uint8_t)b);
    output.w = (uint8_t)(roundf(wMin));

    return output;
}

/**
 * @brief ESP_NOW receive callback for received packets
 *
 * It uses converts given RGB data to RGBW and steer diodes
 *
 * @param recv_info data about sender and reception information
 * @param data pointer to received data buffer
 * @param len lenght of received data in bytes
 */
static void on_data_recv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    if (len == sizeof(output_rgb_struct))
    {
        const output_rgb_struct *frame = (const output_rgb_struct *)data;

        for (int i = 0; i < ZONES_NUMBER; i++)
        {
            rgbw_struct output = rgb_to_rgbw(&frame->rgb[i]);
            led_strip_set_pixel_rgbw(led_strip, i, output.r, output.g, output.b, output.w);
        } 
        led_strip_refresh(led_strip);
    }
}

/**
 * @brief GPIO and RMT initialization
 */
static void init_leds(void)
{
    led_strip_config_t strip_config =
    {
        .strip_gpio_num = LED_STRIP_GPIO,
        .max_leds = ZONES_NUMBER,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRBW,
        .led_model = LED_MODEL_SK6812,
        .flags = 
        {
            .invert_out = false,
        }
    };

    led_strip_rmt_config_t rmt_config =
    {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10000000,
        .flags.with_dma = false,
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    led_strip_clear(led_strip);
    ESP_LOGI("ESP-NOW RX", "Pasek LED zainicjalizowany na GPIO %d (%d diod)", LED_STRIP_GPIO, ZONES_NUMBER);
}

/**
 * @brief Device initialization
 */
void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    init_leds();
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    ESP_ERROR_CHECK(esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE));

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));

    uint8_t my_mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, my_mac);
    ESP_LOGW(TAG, "--------------------------------------------------");
    ESP_LOGW(TAG, "Odbiornik uruchomiony na kanale 1!");
    ESP_LOGW(TAG, "Moj adres MAC: " MACSTR, MAC2STR(my_mac));
    ESP_LOGW(TAG, "--------------------------------------------------");
}

