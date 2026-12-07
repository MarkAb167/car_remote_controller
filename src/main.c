#include "esp_log.h"
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include <stdint.h>
#include "esp_now.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_adc/adc_oneshot.h"

#define JOYSTICK_UART UART_NUM_2
#define JOYSTICK_UART_TX GPIO_NUM_17
#define JOYSTICK_UART_RX GPIO_NUM_16
#define ADDRESS 0

#define JOYSTICK_X ADC_CHANNEL_6 // GPIO34
#define JOYSTICK_Y ADC_CHANNEL_7 // GPIO35
#define JOYSTICK_Z ADC_CHANNEL_4 // GPIO32

#define JOYSTICK_BUTTON GPIO_NUM_25

static adc_oneshot_unit_handle_t joystick_adc;

void app_main()
{
    joystick_init();
    espnow_init();

    int x, y, z;
    uint8_t data[3];
    uint8_t eng0, eng1;
    while (1)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(joystick_adc, JOYSTICK_X, &x));
        ESP_ERROR_CHECK(adc_oneshot_read(joystick_adc, JOYSTICK_Y, &y));
        ESP_ERROR_CHECK(adc_oneshot_read(joystick_adc, JOYSTICK_Z, &z));

        int button = gpio_get_level(JOYSTICK_BUTTON);
        float sensitivity = 0.3f + ((float)z / 4095.0f) * 0.7f;


        x -= 2048;
        y -= 2048;

        if (y > 0)
        {
            if ((y - 100) <= 0)
            {
                vTaskDelay(20);
                continue;
            }
            x /= 20;
            y /= 20;
            x *= sensitivity;
            if (x < 0)
            {
                eng0 = y > (-x)? y + x : 0;
                eng1 = y - x;
            }
            else
            {
                eng0 = y + x;
                eng1 = x < y ? y - x : 0;
            }
        }
        else
        {
            if ((y + 100) >= 0)
            {
                vTaskDelay(20);
                continue;
            }
            x /= 20;
            y /= 20;
            x *= sensitivity;
            if (x < 0)
            {
                eng0 = abs(x < y ? 0 : y - x);
                eng0 |= (1 << 7);
                eng1 = abs(y + x);
                eng1 |= (1 << 7);
            }
            else
            {
                eng0 = abs(y - x);
                eng0 |= (1 << 7);
                eng1 = abs(x > (-y) ? 0 : y + x);
                eng1 |= (1 << 7);
            }
        }
        uint8_t *dp = data;
        *(dp++) = eng0;
        *(dp++) = eng1;
        *(dp++) = button;

        esp_now_send(ADDRESS, dp, sizeof(data));

        vTaskDelay(20);
    }
}

static void espnow_init(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t wifi_config =
        WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&wifi_config));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(
        esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE));

    ESP_ERROR_CHECK(esp_now_init());
}

static void joystick_init(void)
{
    adc_oneshot_unit_init_cfg_t adc_config = {
        .unit_id = ADC_UNIT_1};

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(&adc_config, &joystick_adc));

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12};

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            joystick_adc, JOYSTICK_X, &channel_config));

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            joystick_adc, JOYSTICK_Y, &channel_config));

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            joystick_adc, JOYSTICK_Z, &channel_config));

    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << JOYSTICK_BUTTON),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE};

    ESP_ERROR_CHECK(gpio_config(&button_config));
}