#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>        // Para uint8_t
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/ledc.h"   // Para LEDC (PWM)
#include "esp_log.h"       // Para los logs ESP_LOGI, ESP_LOGE

// Definir el pin del Buffer (buzzer)
#define BUFFER_PIN 19  // Ejemplo de pin GPIO

// Definir las configuraciones para la intensidad del Buffer (PWM)
#define PWM_CHANNEL_BUFFER LEDC_CHANNEL_3
#define PWM_TIMER_BUFFER   LEDC_TIMER_1
#define PWM_FREQ_BUFFER    2000  // Frecuencia en Hz para el buzzer
#define PWM_RESOLUTION_BUFFER LEDC_TIMER_8_BIT  // Resolución de 8 bits para PWM

// Definir el límite de activación del Buffer (ejemplo: 40°C)
#define DEFAULT_BUFFER_LIMIT 40.0

// Declaración de la variable global para almacenar el límite de temperatura
extern float buffer_temp_limit;

// Declaración del mutex para proteger el acceso a recursos compartidos
extern SemaphoreHandle_t xMutex;

// Declaración de la cola donde se almacena la temperatura (proveniente de ADC)
extern QueueHandle_t ADC_lecture;

// Funciones relacionadas con el buzzer
void buffer_init(void);                            // Inicializa el buzzer con PWM
void buffer_set_intensity(uint8_t intensity);      // Configura la intensidad del buzzer
void buffer_set_temp_limit_and_check();  // Cambia el límite y verifica si activar el buzzer
void buffer_task(void *pvParameters);

#endif 
