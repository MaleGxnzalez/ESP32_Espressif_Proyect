/**
 * Application entry point.
 */

#include "nvs_flash.h"
//#include "http_server.h"
#include "wifi_app.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "ntc.h"
#include "rgb_led.h"
#include "http_server.h"
#include "buzzer.h"
#include "fan.h"



#define BLINK_GPIO				2
#define RGB_LED_RED_GPIO		21

SemaphoreHandle_t xMutex;  // Declarar el mutex como variable global
QueueHandle_t temp_limit_queue;
QueueHandle_t temp_limit_fan;
QueueHandle_t rgb_limits_queue;

static const char TAG[] = "MAIN";


static void configure_led(void)
{
    
    gpio_reset_pin(RGB_LED_RED_GPIO);
    gpio_set_direction(RGB_LED_RED_GPIO, GPIO_MODE_OUTPUT);
	
}


void app_main(void)
{
  

    xMutex = xSemaphoreCreateMutex();
    
    if (xMutex == NULL)
    {
        ESP_LOGE("MAIN", "Failed to create mutex");
        return; // Salir si no se pudo crear el mutex
    }

    temp_limit_queue = xQueueCreate(1, sizeof(float));
    if (temp_limit_queue == NULL) {
        ESP_LOGE(TAG, "Error al crear la cola de límite de temperatura");
    }

    temp_limit_fan = xQueueCreate(1, sizeof(temp_limits_t));

    if (temp_limit_queue == NULL) {
    ESP_LOGE("MAIN", "Error al crear la cola de límites de temperatura");
    }

    rgb_limits_queue = xQueueCreate(1, sizeof(rgb_limits_t));
    if (rgb_limits_queue == NULL) {
    ESP_LOGE("MAIN", "Error al crear la cola de rangos rgb");
    }

    

    // Initialize NVS
	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
	{
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	ESP_ERROR_CHECK(ret);

    fan_init();
    configure_led();
	rgb_led_pwm_init();
    buffer_init();
	wifi_app_start();

    xTaskCreate(get_ADC, "get_ADC", 2048, NULL, configMAX_PRIORITIES - 1, NULL);
    xTaskCreate(switch_LED_task, "switch_LED_task", 2048, NULL, 4, NULL);
    xTaskCreate(fan_control_task, "fan_control_task", 2048, NULL, 5, NULL);
    xTaskCreate(buffer_task, "buffer_task", 2048, NULL, 5, NULL);

   

}

