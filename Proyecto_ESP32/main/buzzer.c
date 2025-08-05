#include "buzzer.h"
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "buzzer";

extern QueueHandle_t ADC_lecture;
extern QueueHandle_t temp_limit_queue;

float buffer_temp_limit = DEFAULT_BUFFER_LIMIT;

/* 
void buffer_set_temp_limit_and_check() {
    float current_temp = 0.0;
    float buffer_temp_limit = DEFAULT_BUFFER_LIMIT;  // Valor por defecto si no se puede obtener de la cola

    // Verificar si hay un nuevo límite en la cola
    if (temp_limit_queue != NULL) {
        if (xQueuePeek(temp_limit_queue, &buffer_temp_limit, pdMS_TO_TICKS(50)) == pdTRUE) {
            ESP_LOGI(TAG, "Límite de temperatura obtenido: %.2f", buffer_temp_limit);
        } else {
            ESP_LOGE(TAG, "Error al obtener el límite de temperatura de la cola");
        }
    }

    // Intentar tomar el mutex antes de acceder a la cola de temperatura
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
            ESP_LOGI(TAG, "Temperatura actual leída: %.2f", current_temp);

            // Comparar la temperatura actual con el límite
            if (current_temp >= buffer_temp_limit) {
                buffer_set_intensity(100);  // Activar el buzzer con intensidad máxima
                ESP_LOGI(TAG, "Buzzer activado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            } else {
                buffer_set_intensity(0);  // Desactivar el buzzer
                ESP_LOGI(TAG, "Buzzer desactivado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            }
        } else {
            ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
        }

        xSemaphoreGive(xMutex);
    } else {
        ESP_LOGW(TAG, "No se pudo obtener el semáforo para leer la cola");
    }
} */

void buffer_task(void *pvParameters) {
    float current_temp = 0.0;
    float buffer_temp_limit = DEFAULT_BUFFER_LIMIT;  // Valor por defecto si no se puede obtener de la cola

    while (1) {  // Este loop se ejecutará indefinidamente
        // Verificar si hay un nuevo límite en la cola
        if (temp_limit_queue != NULL) {
            if (xQueuePeek(temp_limit_queue, &buffer_temp_limit, pdMS_TO_TICKS(50)) == pdTRUE) {
                ESP_LOGI(TAG, "Límite de temperatura obtenido: %.2f", buffer_temp_limit);
            } else {
                ESP_LOGE(TAG, "Error al obtener el límite de temperatura de la cola");
            }
        }

        // Intentar tomar el mutex antes de acceder a la cola de temperatura
        if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
            // Leer la temperatura actual desde la cola ADC_lecture
            if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
                ESP_LOGI(TAG, "Temperatura actual leída: %.2f", current_temp);

                // Comparar la temperatura actual con el límite
                if (current_temp >= buffer_temp_limit) {
                    buffer_set_intensity(100);  // Activar el buzzer con intensidad máxima
                    ESP_LOGI(TAG, "Buzzer activado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
                } else {
                    buffer_set_intensity(0);  // Desactivar el buzzer
                    ESP_LOGI(TAG, "Buzzer desactivado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
                }
            } else {
                ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
            }

            xSemaphoreGive(xMutex);  // Liberar el mutex
        } else {
            ESP_LOGW(TAG, "No se pudo obtener el semáforo para leer la cola");
        }

        vTaskDelay(pdMS_TO_TICKS(1000));  // Esperar 1 segundo antes de la próxima verificación
    }
}


/* 
void buffer_set_temp_limit_and_check(float new_limit) {
    // Actualizar el límite de temperatura
    buffer_temp_limit = new_limit;
    ESP_LOGI(TAG, "Nuevo límite de temperatura para el buzzer establecido: %.2f", new_limit);

    // Verificar la temperatura actual y activar/desactivar el buzzer
    float current_temp = 0.0;

    // Intentar tomar el mutex antes de acceder a la cola
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        // Intentar leer la temperatura actual desde la cola
        if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
            ESP_LOGI(TAG, "Temperatura actual leída: %.2f", current_temp);
            
            // Comparar la temperatura actual con el nuevo límite
            if (current_temp >= buffer_temp_limit) {
                buffer_set_intensity(100);  // Activar el buzzer con intensidad máxima
                ESP_LOGI(TAG, "Buzzer activado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            } else {
                buffer_set_intensity(0);  // Desactivar el buzzer
                ESP_LOGI(TAG, "Buzzer desactivado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            }
        } else {
            ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
        }

        // Liberar el mutex después de acceder a la cola
        xSemaphoreGive(xMutex);
    } else {
        ESP_LOGW(TAG, "No se pudo obtener el semáforo para leer la cola");
    }
}
  */
/* 
static QueueHandle_t temp_limit_queue = NULL; // Cola para el límite de temperatura

void buffer_set_temp_limit_and_check(float new_limit) {
    // Si la cola aún no ha sido creada, inicializarla
    if (temp_limit_queue == NULL) {
        temp_limit_queue = xQueueCreate(1, sizeof(float)); // Cola de longitud 1 para el límite de temperatura
        if (temp_limit_queue == NULL) {
            ESP_LOGE(TAG, "Error al crear la cola de límite de temperatura");
            return;
        }
        ESP_LOGI(TAG, "Cola de límite de temperatura creada");
    }

    // Enviar el nuevo límite a la cola
    if (xQueueOverwrite(temp_limit_queue, &new_limit) == pdPASS) {
        ESP_LOGI(TAG, "Nuevo límite de temperatura enviado a la cola: %.2f", new_limit);
    } else {
        ESP_LOGE(TAG, "Error al actualizar el límite de temperatura en la cola");
        return; // Si hay error, no continuar
    }

    // Leer la temperatura actual y activar/desactivar el buzzer
    float current_temp = 0.0;
    float buffer_temp_limit = DEFAULT_BUFFER_LIMIT;  // Valor por defecto si no se puede obtener de la cola

    // Obtener el límite actual de la cola
    if (xQueuePeek(temp_limit_queue, &buffer_temp_limit, pdMS_TO_TICKS(50)) == pdTRUE) {
        ESP_LOGI(TAG, "Límite de temperatura obtenido: %.2f", buffer_temp_limit);
    } else {
        ESP_LOGE(TAG, "Error al obtener el límite de temperatura de la cola");
    }

    // Intentar tomar el mutex antes de acceder a la cola de temperatura
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        if (xQueuePeek(ADC_lecture, &current_temp, pdMS_TO_TICKS(50)) == pdTRUE) {
            ESP_LOGI(TAG, "Temperatura actual leída: %.2f", current_temp);

            // Comparar la temperatura actual con el límite
            if (current_temp >= buffer_temp_limit) {
                buffer_set_intensity(100);  // Activar el buzzer con intensidad máxima
                ESP_LOGI(TAG, "Buzzer activado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            } else {
                buffer_set_intensity(0);  // Desactivar el buzzer
                ESP_LOGI(TAG, "Buzzer desactivado. Temperatura: %.2f, Límite: %.2f", current_temp, buffer_temp_limit);
            }
        } else {
            ESP_LOGE(TAG, "Error al leer la temperatura de la cola");
        }
        xSemaphoreGive(xMutex);
    } else {
        ESP_LOGW(TAG, "No se pudo obtener el semáforo para leer la cola");
    }
} */

void buffer_init(void) {
    ledc_timer_config_t pwm_timer = {
        .speed_mode       = LEDC_HIGH_SPEED_MODE,
        .timer_num        = PWM_TIMER_BUFFER,
        .duty_resolution  = PWM_RESOLUTION_BUFFER,
        .freq_hz          = PWM_FREQ_BUFFER,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&pwm_timer);

    ledc_channel_config_t pwm_channel = {
        .gpio_num       = BUFFER_PIN,
        .speed_mode     = LEDC_HIGH_SPEED_MODE,
        .channel        = PWM_CHANNEL_BUFFER,
        .timer_sel      = PWM_TIMER_BUFFER,
        .duty           = 0,
        .hpoint         = 0
    };
    ledc_channel_config(&pwm_channel);
}


 void buffer_set_intensity(uint8_t intensity) {
    // Limitar el valor de la intensidad al rango de 0 a 255
    if (intensity > 255) {
        intensity = 255;
    }

    // Si la intensidad es 0, apagamos el PWM completamente y el GPIO
    if (intensity == 0) {
        ESP_LOGI("BUZZER", "Apagando el buzzer, intensidad 0");
        
        // Apaga el PWM
        ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_BUFFER, 0);
        ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_BUFFER);
        
        // Opcional: Apagar completamente el buzzer apagando el GPIO
        gpio_set_level(BUFFER_PIN, 0);  // Si el buzzer sigue sonando, intenta apagar el GPIO directamente
        return;  // No seguimos, el buzzer está apagado
    }

    // Convertir la intensidad de 0-255 a un valor de PWM según la resolución configurada
    uint32_t duty = (intensity * ((1 << PWM_RESOLUTION_BUFFER) - 1)) / 255;

    // Configurar el nuevo valor del duty cycle para el buzzer usando el canal y modo configurado
    ledc_set_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_BUFFER, duty);
    ledc_update_duty(LEDC_HIGH_SPEED_MODE, PWM_CHANNEL_BUFFER);

    // Mostrar logs con la intensidad y el nuevo valor del PWM (duty)
    ESP_LOGI("BUZZER", "Intensidad recibida: %d", intensity);
    ESP_LOGI("BUZZER", "Nivel actualizado de PWM: %lu", (unsigned long)duty);
}

