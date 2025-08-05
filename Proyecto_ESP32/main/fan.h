#ifndef FAN_H
#define FAN_H

#include <stdint.h>        // Para uint8_t
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/ledc.h"   // Para LEDC (PWM)
#include "freertos/queue.h"

// Definir el pin del ventilador (PWM)
#define FAN_PIN          18          // Pin GPIO donde está conectado el ventilador
#define FAN_CHANNEL      LEDC_CHANNEL_4  // Nuevo canal PWM para el ventilador
#define FAN_TIMER        LEDC_TIMER_2     // Nuevo temporizador para el ventilador
#define FAN_PWM_FREQ     5000        // Frecuencia en Hz para el PWM del ventilador
#define FAN_PWM_RES      LEDC_TIMER_8_BIT // Resolución de 8 bits para el PWM

// Variables globales para almacenar los límites de temperatura
extern float fan_temp_min;
extern float fan_temp_max;

typedef struct {
    float min_temp;  // Límite mínimo de temperatura
    float max_temp;  // Límite máximo de temperatura
} temp_limits_t;

// Mutex y cola de temperatura
extern SemaphoreHandle_t xMutex;
extern QueueHandle_t ADC_lecture;

// Prototipos de las funciones
void fan_init(void);  // Inicializar el ventilador con PWM
void fan_control_task(void *pvParameters);  // Control del ventilador basado en la temperatura
void fan_set_temp_limits(float min, float max);  // Establecer límites de temperatura desde los text boxes
uint32_t get_current_fan_pwm();

#endif // FAN_H
