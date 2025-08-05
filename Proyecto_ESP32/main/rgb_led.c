/*
 * rgb_led.c
 *
 *  Created on: Oct 11, 2021
 *      Author: kjagu
 */

#include <stdbool.h>

#include "driver/ledc.h"
#include "rgb_led.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "sys/param.h"
#include <stdlib.h>

#include "http_server.h"
#include "tasks_common.h"
#include "wifi_app.h"
#include "cJSON.h"
#include "driver/gpio.h"
#include "driver/adc.h" 

#include <stdlib.h>
#include <math.h>
#include "driver/gpio.h" //Librería para configurar los GPIO
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"    


#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs.h"


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"

#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_sntp.h"


extern QueueHandle_t ADC_lecture; 
extern SemaphoreHandle_t xMutex;
extern QueueHandle_t rgb_limits_queue;
// RGB LED Configuration Array
ledc_info_t ledc_ch[RGB_LED_CHANNEL_NUM];



static const char TAG[] = "rgb_led:";


// handle for rgb_led_pwm_init
//bool g_pwm_init_handle = false;
/* 
int Max_ledR = 255;
int Min_ledR = 0;
int Max_ledG = 255;
int Min_ledG = 0;
int Max_ledB = 255;
int Min_ledB = 0;
 */
/**
 * Initializes the RGB LED settings per channel, including
 * the GPIO for each color, mode and timer configuration.
 */
void rgb_led_pwm_init(void)
{
	int rgb_ch;

	// Red
	ledc_ch[0].channel		= LEDC_CHANNEL_0;
	ledc_ch[0].gpio			= RGB_LED_RED_GPIO;
	ledc_ch[0].mode			= LEDC_HIGH_SPEED_MODE;
	ledc_ch[0].timer_index	= LEDC_TIMER_0;

	// Green
	ledc_ch[1].channel		= LEDC_CHANNEL_1;
	ledc_ch[1].gpio			= RGB_LED_GREEN_GPIO;
	ledc_ch[1].mode			= LEDC_HIGH_SPEED_MODE;
	ledc_ch[1].timer_index	= LEDC_TIMER_0;

	// Blue
	ledc_ch[2].channel		= LEDC_CHANNEL_2;
	ledc_ch[2].gpio			= RGB_LED_BLUE_GPIO;
	ledc_ch[2].mode			= LEDC_HIGH_SPEED_MODE;
	ledc_ch[2].timer_index	= LEDC_TIMER_0;

	// Configure timer zero
	ledc_timer_config_t ledc_timer =
	{
		.duty_resolution	= LEDC_TIMER_8_BIT,
		.freq_hz			= 100,
		.speed_mode			= LEDC_HIGH_SPEED_MODE,
		.timer_num			= LEDC_TIMER_0
	};
	ledc_timer_config(&ledc_timer);

	// Configure channels
	for (rgb_ch = 0; rgb_ch < RGB_LED_CHANNEL_NUM; rgb_ch++)
	{
		ledc_channel_config_t ledc_channel =
		{
			.channel	= ledc_ch[rgb_ch].channel,
			.duty		= 0,
			.hpoint		= 0,
			.gpio_num	= ledc_ch[rgb_ch].gpio,
			.intr_type	= LEDC_INTR_DISABLE,
			.speed_mode = ledc_ch[rgb_ch].mode,
			.timer_sel	= ledc_ch[rgb_ch].timer_index,
		};
		ledc_channel_config(&ledc_channel);
	}

	
}

/* A */
/**
 * Sets the RGB color.
 */
void rgb_led_set_color(uint8_t red, uint8_t green, uint8_t blue)
{
	// Value should be 0 - 255 for 8 bit number
	ledc_set_duty(ledc_ch[0].mode, ledc_ch[0].channel, red);
	ledc_update_duty(ledc_ch[0].mode, ledc_ch[0].channel);

	ledc_set_duty(ledc_ch[1].mode, ledc_ch[1].channel, green);
	ledc_update_duty(ledc_ch[1].mode, ledc_ch[1].channel);

	ledc_set_duty(ledc_ch[2].mode, ledc_ch[2].channel, blue);
	ledc_update_duty(ledc_ch[2].mode, ledc_ch[2].channel);
}

/* 
void switch_LED_task(void *pvParameters) {
    float temperatura = 0.0;
    int red = 0, green = 0, blue = 0;  // Variables para almacenar los valores de RGB

    while (1) {
        // Proteger el acceso a la cola con el mutex
        if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            // Recibir el valor de temperatura desde la cola
            if (xQueuePeek(ADC_lecture, &temperatura, pdMS_TO_TICKS(1000)) == pdTRUE) {
                // Controlar el LED Azul
                if (temperatura >= Min_ledB && temperatura <= Max_ledB) {
                    blue = 0; // Activa el LED Azul
                    ESP_LOGI(TAG, "Cambio azul");
                } else {
                    blue = 255; // Desactiva el LED Azul
                    ESP_LOGI(TAG, "NO Cambio azul");
                }

                // Controlar el LED Verde
                if (temperatura >= Min_ledG && temperatura <= Max_ledG) {
                    green = 0; // Activa el LED Verde
                    ESP_LOGI(TAG, "Cambio verde");
                } else {
                    green = 255; // Desactiva el LED Verde
                    ESP_LOGI(TAG, "NO Cambio verde");
                }

                // Controlar el LED Rojo
                if (temperatura >= Min_ledR && temperatura <= Max_ledR) {
                    red = 0; // Activa el LED Rojo
                    ESP_LOGI(TAG, "Cambio rojo");
                } else {
                    red = 255; // Desactiva el LED Rojo
                    ESP_LOGI(TAG, "NO Cambio rojo");
                }

                ESP_LOGI(TAG, "Temperatura actual: %.2f", temperatura);

                // Configura el color del LED con los valores calculados
                rgb_led_set_color(red, green, blue);
            }

            // Liberar el mutex después de acceder a la cola
            xSemaphoreGive(xMutex);
        } else {
            ESP_LOGW(TAG, "No se pudo obtener el mutex");
        }

        vTaskDelay(pdMS_TO_TICKS(1000)); // Cada 1 segundo
    }
}
 */

void switch_LED_task(void *pvParameters) {
    float temperatura = 0.0;
    int red = 0, green = 0, blue = 0;  // Variables para almacenar los valores de RGB

    // Estructura para almacenar los límites RGB que se reciben de la cola
    rgb_limits_t rgb_limits;

    while (1) {
        // Proteger el acceso a la cola con el mutex
        if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            // Recibir los límites RGB desde la cola primero
            if (xQueuePeek(rgb_limits_queue, &rgb_limits, pdMS_TO_TICKS(50)) == pdTRUE) {
                // Ahora leer la temperatura actual desde la cola
                if (xQueuePeek(ADC_lecture, &temperatura, pdMS_TO_TICKS(1000)) == pdTRUE) {
                    // Controlar el LED Azul
                    if (temperatura >= rgb_limits.min_blue && temperatura <= rgb_limits.max_blue) {
                        blue = 0; // Activa el LED Azul
                        ESP_LOGI(TAG, "Cambio azul");
                    } else {
                        blue = 255; // Desactiva el LED Azul
                        ESP_LOGI(TAG, "NO Cambio azul");
                    }

                    // Controlar el LED Verde
                    if (temperatura >= rgb_limits.min_green && temperatura <= rgb_limits.max_green) {
                        green = 0; // Activa el LED Verde
                        ESP_LOGI(TAG, "Cambio verde");
                    } else {
                        green = 255; // Desactiva el LED Verde
                        ESP_LOGI(TAG, "NO Cambio verde");
                    }

                    // Controlar el LED Rojo
                    if (temperatura >= rgb_limits.min_red && temperatura <= rgb_limits.max_red) {
                        red = 0; // Activa el LED Rojo
                        ESP_LOGI(TAG, "Cambio rojo");
                    } else {
                        red = 255; // Desactiva el LED Rojo
                        ESP_LOGI(TAG, "NO Cambio rojo");
                    }

                    ESP_LOGI(TAG, "Temperatura actual: %.2f", temperatura);

                    // Configura el color del LED con los valores calculados
                    rgb_led_set_color(red, green, blue);
                } else {
                    ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
                }
            } else {
                ESP_LOGE(TAG, "Error al obtener los límites RGB de la cola");
            }

            // Liberar el mutex después de acceder a la cola
            xSemaphoreGive(xMutex);
        } else {
            ESP_LOGW(TAG, "No se pudo obtener el mutex");
        }

        vTaskDelay(pdMS_TO_TICKS(1000)); // Cada 1 segundo
    }
}







































