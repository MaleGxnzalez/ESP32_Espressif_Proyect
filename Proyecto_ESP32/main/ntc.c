#include "ntc.h"
QueueHandle_t ADC_lecture;

static const char TAG[] = "ntc";
void get_ADC(void *pvParameters)
{
    // Inicializa el ADC
    set_adc();

    // Crea una cola de una posición para almacenar el valor de temperatura
    ADC_lecture = xQueueCreate(1, sizeof(float));
    
    // Asegúrate de que la cola haya sido creada correctamente
    if (ADC_lecture == NULL)
    {
        printf("\x1b[31mError creating the queue\x1b[0m\n");
        vTaskDelete(NULL);  // Termina la tarea si no se puede crear la cola
    }

    while (1)
    {
        int adc_val = 0;
        
        // Lee el valor del ADC del sensor NTC
        adc_val = adc1_get_raw(NTC_PIN); 
        
        // Conversión a voltaje y resistencia del NTC
        float adc_value = (float)adc_val;
        float Vol_NTC = (Vol_REF * adc_value) / 4095;
        float R_NTC = R_FIXED / ((Vol_REF / Vol_NTC) - 1);

        // Calcula la temperatura en Kelvin y luego en Celsius
        float Temperatura_Kelvin = 1 / ((log(R_NTC / R0_NTC) / Beta) + (1 / Temp0));
        float Temperatura_Celcius = Temperatura_Kelvin - 273.15;


       if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE)
        {
        // Envía el valor de temperatura a la cola usando xQueueSendToFront
           if (xQueueOverwrite(ADC_lecture, &Temperatura_Celcius) != pdPASS)
           {
               printf("\x1b[31mError sending to queue\x1b[0m\n");
           }
           xSemaphoreGive(xMutex); // Liberar el mutex
        }
        // Añadir un pequeño delay para la próxima lectura del ADC
        vTaskDelay(pdMS_TO_TICKS(1000));  // 1 segundo entre cada lectura
    }
}


esp_err_t set_adc(void)
{
    adc1_config_channel_atten(NTC_PIN, ADC_ATTEN_DB_11); // Aquí se escoge el canar a utilizar y la ateniación que deseamos de acuerdo a nuestra señal
    adc1_config_width(ADC_WIDTH_BIT_12);                 // Aquí se escoge la resolución que deseamos para el ADC
    ESP_LOGI(TAG, "ADC configured");
    return ESP_OK;
}




