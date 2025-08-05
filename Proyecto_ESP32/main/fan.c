#include "fan.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "driver/ledc.h"   // Para LEDC (PWM)
#include "esp_log.h"       // Para los logs ESP_LOGI, ESP_LOGE

// Variables globales para almacenar los límites de temperatura
//float fan_temp_min = 0.0;
//float fan_temp_max = 100.0;

extern QueueHandle_t temp_limit_fan;

static const char *TAG = "FAN";

// Función para inicializar el ventilador con PWM
void fan_init(void) {
    // Configurar el temporizador para el PWM del ventilador
    ledc_timer_config_t fan_pwm_timer = {
        .speed_mode       = LEDC_HIGH_SPEED_MODE,  // Modo de alta velocidad
        .timer_num        = FAN_TIMER,             // Usando el temporizador configurado
        .duty_resolution  = FAN_PWM_RES,           // Resolución de PWM
        .freq_hz          = FAN_PWM_FREQ,          // Frecuencia de PWM
        .clk_cfg          = LEDC_AUTO_CLK          // Configuración automática del reloj
    };

    // Verificar si la configuración del temporizador es exitosa
    esp_err_t err = ledc_timer_config(&fan_pwm_timer);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error inicializando temporizador LEDC para el ventilador: %s", esp_err_to_name(err));
        return;
    }

    // Configurar el canal PWM para el ventilador
    ledc_channel_config_t fan_pwm_channel = {
        .gpio_num       = FAN_PIN,                 // Pin GPIO del ventilador
        .speed_mode     = LEDC_HIGH_SPEED_MODE,    // Modo de alta velocidad
        .channel        = FAN_CHANNEL,             // Canal configurado
        .timer_sel      = FAN_TIMER,               // Asignado al temporizador configurado
        .duty           = 0,                       // Inicialmente apagado
        .hpoint         = 0
    };

    // Verificar si la configuración del canal es exitosa
    err = ledc_channel_config(&fan_pwm_channel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error inicializando canal LEDC para el ventilador: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "Ventilador inicializado correctamente con PWM en GPIO %d", FAN_PIN);
}

/* 
// Función para establecer los límites de temperatura desde los text boxes
void fan_set_temp_limits(float min, float max) {
    fan_temp_min = min;
    fan_temp_max = max;
    ESP_LOGI(TAG, "Límites de temperatura actualizados: Min = %.2f, Max = %.2f", fan_temp_min, fan_temp_max);
} */
 

/* 
void fan_control_task(void *pvParameters) {
    float current_temp = 0.0;

    while (1) {
        // Intentar tomar el mutex antes de acceder a la cola
        if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            // Leer la temperatura actual desde la cola
            if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
                // Si la temperatura está fuera de los límites, apagar el ventilador
                if (current_temp < fan_temp_min || current_temp > fan_temp_max) {
                    // Apagar el ventilador si está por debajo del mínimo o por encima del máximo
                    ledc_set_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL, 0);  // Apagar el ventilador
                    ledc_update_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);
                    ESP_LOGI(TAG, "Ventilador apagado. Temperatura actual: %.2f", current_temp);
                }
                // Si la temperatura está dentro de los límites, ajustar el PWM proporcionalmente
                else if (current_temp >= fan_temp_min && current_temp <= fan_temp_max) {
                    // Calcular el valor de PWM basado en una regla de tres simple
                    uint32_t duty = ((current_temp - fan_temp_min) * ((1 << FAN_PWM_RES) - 1)) / (fan_temp_max - fan_temp_min);

                    // Aplicar el duty al ventilador
                    ledc_set_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL, duty);
                    ledc_update_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);

                    ESP_LOGI(TAG, "Ventilador encendido con PWM = %lu. Temperatura actual: %.2f", (unsigned long)duty, current_temp);
                }
            } else {
                ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
            }

            // Liberar el mutex después de acceder a la cola
            xSemaphoreGive(xMutex);
        } else {
            ESP_LOGW(TAG, "No se pudo obtener el semáforo para leer la cola");
        }

        vTaskDelay(pdMS_TO_TICKS(500));  // Esperar 500 ms antes de la próxima iteración
    }
} */

void fan_control_task(void *pvParameters) {
    float current_temp = 0.0;
    temp_limits_t temp_limits;

    while (1) {


        if (xQueuePeek(temp_limit_fan, &temp_limits, pdMS_TO_TICKS(50)) == pdTRUE) {
            ESP_LOGI("FAN", "Límites obtenidos de la cola: Min = %.2f, Max = %.2f", temp_limits.min_temp, temp_limits.max_temp);
            // Intentar tomar el mutex antes de acceder a la cola
            if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            // Leer la temperatura actual desde la cola
                if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
                // Si la temperatura está fuera de los límites, apagar el ventilador
                    if (current_temp < temp_limits.min_temp || current_temp > temp_limits.max_temp) {
                    // Apagar el ventilador si está por debajo del mínimo o por encima del máximo
                    ledc_set_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL, 0);  // Apagar el ventilador
                    ledc_update_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);
                    ESP_LOGI(TAG, "Ventilador apagado. Temperatura actual: %.2f", current_temp);
                }
                // Si la temperatura está dentro de los límites, ajustar el PWM proporcionalmente
                else if (current_temp >= temp_limits.min_temp && current_temp <= temp_limits.max_temp) {
                       uint32_t duty = ((current_temp - temp_limits.min_temp) * ((1 << FAN_PWM_RES) - 1)) / (temp_limits.max_temp - temp_limits.min_temp);

                        // Aplicar el duty al ventilador
                        ledc_set_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL, duty);
                        ledc_update_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);

                        ESP_LOGI("FAN", "Ventilador encendido con PWM = %lu. Temperatura actual: %.2f", (unsigned long)duty, current_temp);
                    }
                } else {
                    ESP_LOGE("FAN", "Error al leer la temperatura de la cola");
                }

                // Liberar el mutex después de acceder a la cola
                xSemaphoreGive(xMutex);
            } else {
                ESP_LOGW("FAN", "No se pudo obtener el semáforo para leer la cola");
            }
        } else {
            ESP_LOGW("FAN", "No se pudo obtener los límites de temperatura de la cola");
        }

        vTaskDelay(pdMS_TO_TICKS(500));  // Esperar 500 ms antes de la próxima iteración
    }
}

/* 
// Función para obtener el valor actual del PWM del ventilador
uint32_t get_current_fan_pwm() {
    // Obtener el valor actual de PWM usando el canal configurado para el ventilador
    uint32_t current_pwm = ledc_get_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);  // Usar el modo de alta velocidad
    ESP_LOGI("FAN", "El valor actual de PWM del ventilador es: %lu", (unsigned long)current_pwm);

    return current_pwm;
}
 */

uint32_t get_current_fan_pwm() { 
    // Obtener el valor actual de PWM usando el canal configurado para el ventilador
    uint32_t current_pwm = ledc_get_duty(LEDC_HIGH_SPEED_MODE, FAN_CHANNEL);  // Usar el modo de alta velocidad

    // Convertir el valor actual de PWM (0-255) a porcentaje (0-100)
    uint32_t pwm_percentage = (current_pwm * 100) / 255;

    // Imprimir el porcentaje de PWM
    ESP_LOGI("FAN", "El porcentaje actual de PWM del ventilador es: %lu%%", (unsigned long)pwm_percentage);

    return pwm_percentage;
}


