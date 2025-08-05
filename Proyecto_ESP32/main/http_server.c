/*
 * http_server.c
 *
 *  Created on: Oct 20, 2021
 *      Author: kjagu
 */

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


#include "rgb_led.h"

#include "ntc.h"  // Incluir el encabezado donde se declara ntc_init_adc
#include "buzzer.h"
#include "fan.h"

//extern QueueHandle_t ADC_lecture; // Cola que contiene los valores de temperatura del NTC
//extern SemaphoreHandle_t xMutex;


// Estructura para almacenar los rangos de cada color
typedef struct {
    int min_red;
    int max_red;
    int min_green;
    int max_green;
    int min_blue;
    int max_blue;
} RGBRanges;

RGBRanges rgb_ranges = {0, 255, 0, 255, 0, 255}; // Inicializar rangos por defecto


// Tag used for ESP serial console messages
static const char TAG[] = "http_server";


// Wifi connect status
static int g_wifi_connect_status = NONE;

// Firmware update status
static int g_fw_update_status = OTA_UPDATE_PENDING;

extern QueueHandle_t temp_limit_queue;
extern QueueHandle_t temp_limit_fan;
extern QueueHandle_t rgb_limits_queue;
// HTTP server task handle
static httpd_handle_t http_server_handle = NULL;

// HTTP server monitor task handle
static TaskHandle_t task_http_server_monitor = NULL;

// Queue handle used to manipulate the main queue of events
static QueueHandle_t http_server_monitor_queue_handle;

/**
 * ESP32 timer configuration passed to esp_timer_create.
 *///para actualizacion con el OTA
const esp_timer_create_args_t fw_update_reset_args = {
		.callback = &http_server_fw_update_reset_callback,
		.arg = NULL,
		.dispatch_method = ESP_TIMER_TASK,
		.name = "fw_update_reset"
};
esp_timer_handle_t fw_update_reset;

// Embedded files: JQuery, index.html, app.css, app.js and favicon.ico files
extern const uint8_t jquery_3_3_1_min_js_start[]	asm("_binary_jquery_3_3_1_min_js_start");
extern const uint8_t jquery_3_3_1_min_js_end[]		asm("_binary_jquery_3_3_1_min_js_end");
extern const uint8_t index_html_start[]				asm("_binary_index_html_start");
extern const uint8_t index_html_end[]				asm("_binary_index_html_end");
extern const uint8_t app_css_start[]				asm("_binary_app_css_start");
extern const uint8_t app_css_end[]					asm("_binary_app_css_end");
extern const uint8_t app_js_start[]					asm("_binary_app_js_start");
extern const uint8_t app_js_end[]					asm("_binary_app_js_end");
extern const uint8_t favicon_ico_start[]			asm("_binary_favicon_ico_start");
extern const uint8_t favicon_ico_end[]				asm("_binary_favicon_ico_end");

uint8_t s_led_state = 0;

/* 
static esp_err_t rgb_led_set_handler(httpd_req_t *req) {
    char buf[100];
    int ret, red = 0, green = 0, blue = 0;

    // Lee los datos de la solicitud
    if ((ret = httpd_req_recv(req, buf, sizeof(buf))) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';  // Termina la cadena

    // Parsear los valores de JSON
    sscanf(buf, "{\"red\":%d,\"green\":%d,\"blue\":%d}", &red, &green, &blue);
    ESP_LOGI(TAG, "Red: %d, Green: %d, Blue: %d", red, green, blue);

    // Llama a la función para ajustar el color
    rgb_led_set_color(red, green, blue);

    // Respuesta exitosa
    httpd_resp_send(req, "LED color changed", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
} */

static esp_err_t rgb_led_set_handler(httpd_req_t *req) {
    char buf[100];
    int ret, red = 0, green = 0, blue = 0;

    // Lee los datos de la solicitud
    if ((ret = httpd_req_recv(req, buf, sizeof(buf))) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';  // Termina la cadena

    // Parsear los valores de JSON
    sscanf(buf, "{\"red\":%d,\"green\":%d,\"blue\":%d}", &red, &green, &blue);
    ESP_LOGI(TAG, "Red: %d, Green: %d, Blue: %d", red, green, blue);

    // Invertir los valores para el LED de cátodo común
    red = 255 - red;
    green = 255 - green;
    blue = 255 - blue;

    ESP_LOGI(TAG, "Red (invertido): %d, Green (invertido): %d, Blue (invertido): %d", red, green, blue);

    // Llama a la función para ajustar el color
    rgb_led_set_color(red, green, blue);

    // Respuesta exitosa
    httpd_resp_send(req, "LED color changed", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
/* 
//Handler de switchledtask
static esp_err_t http_server_set_rgb_range_handler(httpd_req_t *req) {
    char content[100];
    
    // Leer el contenido del cuerpo de la solicitud
    int ret = httpd_req_recv(req, content, sizeof(content));
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);  // Tiempo de espera agotado
        }
        return ESP_FAIL;
    }
    
    // Parsear el JSON recibido
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
        return ESP_FAIL;
    }

    // Extraer valores de los campos JSON
    cJSON *min_red_json = cJSON_GetObjectItem(json, "min_red");
    cJSON *max_red_json = cJSON_GetObjectItem(json, "max_red");
    cJSON *min_green_json = cJSON_GetObjectItem(json, "min_green");
    cJSON *max_green_json = cJSON_GetObjectItem(json, "max_green");
    cJSON *min_blue_json = cJSON_GetObjectItem(json, "min_blue");
    cJSON *max_blue_json = cJSON_GetObjectItem(json, "max_blue");

    if (min_red_json && max_red_json && min_green_json && max_green_json && min_blue_json && max_blue_json) {
        // Actualizar los valores de los rangos RGB
        Min_ledR = min_red_json->valueint;
        Max_ledR = max_red_json->valueint;
        Min_ledG = min_green_json->valueint;
        Max_ledG = max_green_json->valueint;
        Min_ledB = min_blue_json->valueint;
        Max_ledB = max_blue_json->valueint;

        // Loggear los nuevos valores para depuración
        ESP_LOGI(TAG, "Valores RGB: R(%d-%d), G(%d-%d), B(%d-%d)", 
                 Min_ledR, Max_ledR, Min_ledG, Max_ledG, Min_ledB, Max_ledB);

        // Responder con éxito
        httpd_resp_set_type(req, "application/json");
        httpd_resp_send(req, "{\"status\":\"success\"}", strlen("{\"status\":\"success\"}"));
		ESP_LOGI(TAG, "Succes");
    } else {
        // Error si no se encuentran los campos adecuados
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing fields in JSON");
    }

    // Liberar memoria del JSON
    cJSON_Delete(json);
    return ESP_OK;
}
 */

// Handler de switchledtask
static esp_err_t http_server_set_rgb_range_handler(httpd_req_t *req) {
    char content[100];

    // Leer el contenido del cuerpo de la solicitud
    int ret = httpd_req_recv(req, content, sizeof(content));
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);  // Tiempo de espera agotado
        }
        return ESP_FAIL;
    }

    // Parsear el JSON recibido
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
        return ESP_FAIL;
    }

    // Extraer valores de los campos JSON
    cJSON *min_red_json = cJSON_GetObjectItem(json, "min_red");
    cJSON *max_red_json = cJSON_GetObjectItem(json, "max_red");
    cJSON *min_green_json = cJSON_GetObjectItem(json, "min_green");
    cJSON *max_green_json = cJSON_GetObjectItem(json, "max_green");
    cJSON *min_blue_json = cJSON_GetObjectItem(json, "min_blue");
    cJSON *max_blue_json = cJSON_GetObjectItem(json, "max_blue");

    if (min_red_json && max_red_json && min_green_json && max_green_json && min_blue_json && max_blue_json) {
        // Crear la estructura para enviar a la cola
        rgb_limits_t new_rgb_limits = {
            .min_red = min_red_json->valueint,
            .max_red = max_red_json->valueint,
            .min_green = min_green_json->valueint,
            .max_green = max_green_json->valueint,
            .min_blue = min_blue_json->valueint,
            .max_blue = max_blue_json->valueint
        };

        // Enviar los valores de los límites RGB a la cola usando xQueueOverwrite
        if (xQueueOverwrite(rgb_limits_queue, &new_rgb_limits) != pdTRUE) {
            ESP_LOGE(TAG, "Error al enviar los límites RGB a la cola");
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Error interno");
        } else {
            // Log para depuración
            ESP_LOGI(TAG, "Valores RGB enviados a la cola: R(%d-%d), G(%d-%d), B(%d-%d)", 
                     new_rgb_limits.min_red, new_rgb_limits.max_red, 
                     new_rgb_limits.min_green, new_rgb_limits.max_green, 
                     new_rgb_limits.min_blue, new_rgb_limits.max_blue);

            // Responder con éxito
            httpd_resp_set_type(req, "application/json");
            httpd_resp_send(req, "{\"status\":\"success\"}", strlen("{\"status\":\"success\"}"));
        }
    } else {
        // Error si no se encuentran los campos adecuados
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing fields in JSON");
    }

    // Liberar memoria del JSON
    cJSON_Delete(json);
    return ESP_OK;
}

void toogle_led( void )
{
	

	s_led_state = !s_led_state;
	gpio_set_level(BLINK_GPIO, s_led_state);

}


static esp_err_t http_server_set_buffer_intensity_handler(httpd_req_t *req) {
    char buf[100];  // Ajusta el tamaño del buffer para recibir correctamente el JSON
    int ret;
    int intensity;

    // Leer los datos enviados desde el cliente
    if ((ret = httpd_req_recv(req, buf, sizeof(buf) - 1)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';  // Asegurar que el buffer tiene terminación nula

    // Log para verificar el JSON recibido
    ESP_LOGI(TAG, "JSON recibido: %s", buf);

    // Parsear el JSON recibido para extraer el valor de "intensity"
    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        ESP_LOGE(TAG, "Formato JSON inválido");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON format");
        return ESP_FAIL;
    }

    cJSON *intensity_item = cJSON_GetObjectItem(json, "intensity");
    if (!cJSON_IsNumber(intensity_item)) {
        ESP_LOGE(TAG, "El campo 'intensity' está faltando o no es un número");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing or invalid 'intensity' value");
        cJSON_Delete(json);  // Liberar memoria del objeto JSON
        return ESP_FAIL;
    }

    // Obtener el valor de intensidad
    intensity = intensity_item->valueint;

    // Asegurarse de que la intensidad esté dentro del rango permitido (0-255)
    if (intensity < 0 || intensity > 255) {
        ESP_LOGE(TAG, "Valor de intensidad fuera del rango permitido (0-255)");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Intensity out of range");
        cJSON_Delete(json);
        return ESP_FAIL;
    }

    // Cambiar la intensidad del buzzer
    buffer_set_intensity(intensity);

    // Enviar una respuesta de éxito
    httpd_resp_send(req, "Buffer intensity set", HTTPD_RESP_USE_STRLEN);

    // Log para confirmar el cambio de intensidad
    ESP_LOGI(TAG, "Intensidad del buzzer cambiada a: %d%%", intensity);

    // Liberar memoria del objeto JSON
    cJSON_Delete(json);

    return ESP_OK;
}

/* 
static esp_err_t http_server_set_buzzer_limit_handler(httpd_req_t *req) {
    char buf[100];
    int ret;
    
    // Leer los datos enviados desde el cliente
    if ((ret = httpd_req_recv(req, buf, sizeof(buf) - 1)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';  // Asegurarse de que la cadena esté terminada en null

    // Log para verificar el JSON recibido
    ESP_LOGI(TAG, "JSON recibido: %s", buf);

    // Parsear el JSON recibido
    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        ESP_LOGE(TAG, "Error en el formato del JSON");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Formato JSON inválido");
        return ESP_FAIL;
    }

    // Extraer el valor "limit" del JSON
    cJSON *limit_item = cJSON_GetObjectItem(json, "limit");
    if (!cJSON_IsNumber(limit_item)) {
        ESP_LOGE(TAG, "Falta el campo 'limit' o no es un número");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Falta 'limit' o no es válido");
        cJSON_Delete(json);  // Liberar la memoria del objeto JSON
        return ESP_FAIL;
    }

    // Obtener el nuevo valor del límite
    float new_limit = (float) limit_item->valuedouble;
    
    // Actualizar el límite de temperatura del buzzer
    buffer_set_temp_limit_and_check(new_limit);

    // Enviar respuesta exitosa
    httpd_resp_send(req, "Límite de temperatura del buzzer establecido y verificado", HTTPD_RESP_USE_STRLEN);
    ESP_LOGI(TAG, "Límite de temperatura actualizado a: %.2f", new_limit);

    // Liberar la memoria del objeto JSON
    cJSON_Delete(json);

    return ESP_OK;
}
 */


static esp_err_t http_server_set_buzzer_limit_handler(httpd_req_t *req) {
    char buf[100];
    int ret;
    
    // Leer los datos enviados desde el cliente
    if ((ret = httpd_req_recv(req, buf, sizeof(buf) - 1)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    buf[ret] = '\0';  // Asegurarse de que la cadena esté terminada en null

    ESP_LOGI(TAG, "JSON recibido: %s", buf);

    // Parsear el JSON recibido
    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        ESP_LOGE(TAG, "Error en el formato del JSON");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Formato JSON inválido");
        return ESP_FAIL;
    }

    // Extraer el valor "limit" del JSON
    cJSON *limit_item = cJSON_GetObjectItem(json, "limit");
    if (!cJSON_IsNumber(limit_item)) {
        ESP_LOGE(TAG, "Falta el campo 'limit' o no es un número");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Falta 'limit' o no es válido");
        cJSON_Delete(json);
        return ESP_FAIL;
    }

    // Obtener el nuevo valor del límite
    float new_limit = (float) limit_item->valuedouble;

    // Enviar el nuevo límite a la cola
    if (temp_limit_queue != NULL) {
        if (xQueueOverwrite(temp_limit_queue, &new_limit) == pdPASS) {
            ESP_LOGI(TAG, "Límite de temperatura enviado a la cola: %.2f", new_limit);
        } else {
            ESP_LOGE(TAG, "Error al enviar el límite de temperatura a la cola");
        }
    } else {
        ESP_LOGE(TAG, "La cola de límite de temperatura no está inicializada");
    }

    // Enviar respuesta exitosa
    httpd_resp_send(req, "Límite de temperatura del buzzer establecido", HTTPD_RESP_USE_STRLEN);
    ESP_LOGI(TAG, "Límite de temperatura actualizado a: %.2f", new_limit);

    cJSON_Delete(json);
    return ESP_OK;
}


// Manejador HTTP para obtener la lectura del NTC y enviarla en formato JSON
static esp_err_t http_server_get_ntc_sensor_readings_json_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "/dhtSensor.json requested");

    // Declarar una variable para almacenar el valor recibido de la cola
    float temperatura_celsius = 0.0;


    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(50)) == pdTRUE)
    {
    // Intentar recibir el valor de la cola ADC_lecture (espera 50ms)
      if (xQueuePeek(ADC_lecture, &temperatura_celsius, 0) == pdTRUE)
       {
        // Si el valor fue recibido correctamente, se formatea el JSON con el valor recibido
        char ntcSensorJSON[100];
        sprintf(ntcSensorJSON, "{\"temp\":\"%.1f\"}", temperatura_celsius); // Formatear con el valor recibido

        // Configura el tipo de respuesta como JSON
        httpd_resp_set_type(req, "application/json");

        // Envía la respuesta al cliente
        httpd_resp_send(req, ntcSensorJSON, strlen(ntcSensorJSON));
       }
       else
       {
        // Si no se pudo recibir el valor, se responde con un error
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to get temperature reading");
       }

	xSemaphoreGive(xMutex);  // Liberar el mutex
    }
    else
    {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to take mutex");
    }

    return ESP_OK;
}


static esp_err_t http_server_toogle_led_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "/toogle_led.json requested");

	toogle_led();

	// Cerrar la conexion
    httpd_resp_set_hdr(req, "Connection", "close");
    httpd_resp_send(req, NULL, 0);
    
	return ESP_OK;
}


/*  variables globales 
static esp_err_t http_server_set_fan_limits_handler(httpd_req_t *req) {
    char content[100];
    int ret;

    // Leer los datos enviados por el cliente
    if ((ret = httpd_req_recv(req, content, sizeof(content) - 1)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    content[ret] = '\0'; // Asegurarse de que los datos son un string válido

    // Parsear el contenido JSON
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        ESP_LOGE("HTTP", "Formato JSON inválido");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Formato JSON inválido");
        return ESP_FAIL;
    }

    // Extraer los valores del JSON
    cJSON *min_temp_json = cJSON_GetObjectItem(json, "min_temp");
    cJSON *max_temp_json = cJSON_GetObjectItem(json, "max_temp");

    // Verificar si los valores existen y son correctos
    if (!cJSON_IsNumber(min_temp_json) || !cJSON_IsNumber(max_temp_json)) {
        ESP_LOGE("HTTP", "Faltan los campos 'min_temp' o 'max_temp' o no son válidos");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Faltan 'min_temp' o 'max_temp'");
        cJSON_Delete(json); // Liberar la memoria JSON
        return ESP_FAIL;
    }

    // Actualizar los límites globales de temperatura
    fan_set_temp_limits(min_temp_json->valuedouble, max_temp_json->valuedouble);

    // Responder al cliente con un mensaje de éxito
    httpd_resp_sendstr(req, "{\"status\":\"ok\"}");

    // Liberar el JSON
    cJSON_Delete(json);

    ESP_LOGI("HTTP", "Límites de temperatura actualizados: Min %.2f, Max %.2f", min_temp_json->valuedouble, max_temp_json->valuedouble);

    return ESP_OK;
}
 */

static esp_err_t http_server_set_fan_limits_handler(httpd_req_t *req) {
    char content[100];
    int ret;

    // Leer los datos enviados por el cliente
    if ((ret = httpd_req_recv(req, content, sizeof(content) - 1)) <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    content[ret] = '\0'; // Asegurarse de que los datos son un string válido

    // Parsear el contenido JSON
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        ESP_LOGE("HTTP", "Formato JSON inválido");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Formato JSON inválido");
        return ESP_FAIL;
    }

    // Extraer los valores del JSON
    cJSON *min_temp_json = cJSON_GetObjectItem(json, "min_temp");
    cJSON *max_temp_json = cJSON_GetObjectItem(json, "max_temp");

    // Verificar si los valores existen y son correctos
    if (!cJSON_IsNumber(min_temp_json) || !cJSON_IsNumber(max_temp_json)) {
        ESP_LOGE("HTTP", "Faltan los campos 'min_temp' o 'max_temp' o no son válidos");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Faltan 'min_temp' o 'max_temp'");
        cJSON_Delete(json); // Liberar la memoria JSON
        return ESP_FAIL;
    }

    // Obtener los valores de límite mínimo y máximo
    float min_temp = (float) min_temp_json->valuedouble;
    float max_temp = (float) max_temp_json->valuedouble;

    // Crear una estructura con los valores de límite mínimo y máximo
    temp_limits_t limits;
    limits.min_temp = min_temp;
    limits.max_temp = max_temp;

    // Enviar la estructura a la cola usando xQueueOverwrite
    if (xQueueOverwrite(temp_limit_fan, &limits) != pdTRUE) {
        ESP_LOGE("HTTP", "Error al sobrescribir los límites de temperatura en la cola");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Error interno al sobrescribir la cola");
        cJSON_Delete(json); // Liberar el JSON
        return ESP_FAIL;
    } else {
        ESP_LOGI("HTTP", "Límites enviados a la cola: Min %.2f, Max %.2f", min_temp, max_temp);
    }

    // Responder al cliente con un mensaje de éxito
    httpd_resp_sendstr(req, "{\"status\":\"ok\"}");

    // Liberar el JSON
    cJSON_Delete(json);

    return ESP_OK;
}

static esp_err_t http_server_get_fan_pwm_handler(httpd_req_t *req) {
    char response[50];
    
    // Obtener el valor actual de PWM del ventilador
    uint32_t pwm_value = get_current_fan_pwm(); // Esta función debe retornar el valor actual del PWM

    // Formatear la respuesta JSON con el valor actual del PWM
    snprintf(response, sizeof(response), "{\"pwm\": %lu}", (unsigned long)pwm_value);

    // Configurar el tipo de respuesta y enviar los datos
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, response, strlen(response));

    ESP_LOGI("HTTP", "Valor actual de PWM enviado: %lu", (unsigned long)pwm_value);


    return ESP_OK;
}

 

void save_buzzer_and_rgb_limits(float buzzer_limit, int min_red, int max_red, int min_green, int max_green, int min_blue, int max_blue) {
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));

    // Guardar el límite de activación del buzzer como float
    ESP_ERROR_CHECK(nvs_set_u32(nvs_handle, "buzzer_limit", buzzer_limit));

    // Guardar los rangos RGB
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "min_red", min_red));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "max_red", max_red));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "min_green", min_green));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "max_green", max_green));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "min_blue", min_blue));
    ESP_ERROR_CHECK(nvs_set_i32(nvs_handle, "max_blue", max_blue));

    // Confirmar los cambios
    ESP_ERROR_CHECK(nvs_commit(nvs_handle));
    
    // Cerrar el manejador NVS
    nvs_close(nvs_handle);

    ESP_LOGI("NVS", "Parámetros de buzzer y RGB guardados en la flash");
}

void load_buzzer_and_rgb_limits(float *buzzer_limit, int *min_red, int *max_red, int *min_green, int *max_green, int *min_blue, int *max_blue) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE("NVS", "Error opening NVS handle");
        return;
    }

    // Leer los valores de la NVS, proporcionando valores predeterminados si faltan
    err = nvs_get_u32(nvs_handle, "buzzer_limit", buzzer_limit);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No buzzer limit found, using default");
        *buzzer_limit = 20.0;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "min_red", min_red);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No min_red found, using default");
        *min_red = 0;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "max_red", max_red);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No max_red found, using default");
        *max_red = 255;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "min_green", min_green);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No min_green found, using default");
        *min_green = 0;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "max_green", max_green);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No max_green found, using default");
        *max_green = 255;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "min_blue", min_blue);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No min_blue found, using default");
        *min_blue = 0;  // Valor por defecto
    }

    err = nvs_get_i32(nvs_handle, "max_blue", max_blue);
    if (err != ESP_OK) {
        ESP_LOGW("NVS", "No max_blue found, using default");
        *max_blue = 255;  // Valor por defecto
    }

    // Cerrar el manejador NVS
    nvs_close(nvs_handle);
    
    ESP_LOGI("NVS", "Parámetros de buzzer y RGB cargados desde la flash");
}

bool nvs_buzzer_and_rgb_limits_exist() {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        return false;
    }

    float buzzer_limit;
    err = nvs_get_u32(nvs_handle, "buzzer_limit", &buzzer_limit);
    if (err != ESP_OK) {
        nvs_close(nvs_handle);
        return false;
    }

    int min_red;
    err = nvs_get_i32(nvs_handle, "min_red", &min_red);
    nvs_close(nvs_handle);

    return err == ESP_OK;
}


static esp_err_t save_buzzer_and_rgb_limits_handler(httpd_req_t *req) {
    ESP_LOGI("HTTP", "Received request for saving default settings");

    // Aumentar el tamaño del buffer si es necesario
    char content[200];  
    int ret = httpd_req_recv(req, content, sizeof(content) - 1);

    // Verifica si se recibió el contenido correctamente
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    content[ret] = '\0';  // Asegurar que el buffer tiene terminación nula

    // Mostrar el contenido recibido (JSON)
    ESP_LOGI("HTTP", "Received JSON: %s", content);

    // Parsear el contenido JSON
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        ESP_LOGE("HTTP", "Invalid JSON format");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON format");
        return ESP_FAIL;
    }

    // Extraer los valores JSON y verificar cada uno
    cJSON *buzzerLimitJson = cJSON_GetObjectItem(json, "buzzer_limit");
    cJSON *minRedJson = cJSON_GetObjectItem(json, "red_min");
    cJSON *maxRedJson = cJSON_GetObjectItem(json, "red_max");
    cJSON *minGreenJson = cJSON_GetObjectItem(json, "green_min");
    cJSON *maxGreenJson = cJSON_GetObjectItem(json, "green_max");
    cJSON *minBlueJson = cJSON_GetObjectItem(json, "blue_min");
    cJSON *maxBlueJson = cJSON_GetObjectItem(json, "blue_max");

    // Verifica que todos los campos existan y sean correctos
    if (!cJSON_IsNumber(buzzerLimitJson) || !cJSON_IsNumber(minRedJson) || !cJSON_IsNumber(maxRedJson) ||
        !cJSON_IsNumber(minGreenJson) || !cJSON_IsNumber(maxGreenJson) || !cJSON_IsNumber(minBlueJson) || !cJSON_IsNumber(maxBlueJson)) {
        ESP_LOGE("HTTP", "Missing or invalid parameters in JSON");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing or invalid parameters");
        cJSON_Delete(json);  // Liberar memoria JSON
        return ESP_FAIL;
    }

    // Extraer los valores y convertirlos
    float buzzer_limit = buzzerLimitJson->valuedouble;
    int min_red = minRedJson->valueint;
    int max_red = maxRedJson->valueint;
    int min_green = minGreenJson->valueint;
    int max_green = maxGreenJson->valueint;
    int min_blue = minBlueJson->valueint;
    int max_blue = maxBlueJson->valueint;

    // Log para ver si los valores se extrajeron correctamente
    ESP_LOGI("HTTP", "Buzzer Limit: %.2f, Min Red: %d, Max Red: %d", buzzer_limit, min_red, max_red);
    ESP_LOGI("HTTP", "Min Green: %d, Max Green: %d, Min Blue: %d, Max Blue: %d", min_green, max_green, min_blue, max_blue);

    // Guardar los valores en la flash (NVS)
    save_buzzer_and_rgb_limits(buzzer_limit, min_red, max_red, min_green, max_green, min_blue, max_blue);

    // Verificar si los valores se guardaron correctamente (nvs_buzzer_and_rgb_limits_exist)
    bool exist = nvs_buzzer_and_rgb_limits_exist();
    if (exist) {
        ESP_LOGI("HTTP", "Buzzer and RGB limits exist in NVS");
    } else {
        ESP_LOGE("HTTP", "Failed to save Buzzer and RGB limits in NVS");
    }

    // Cargar los valores desde NVS para verificar
    float loaded_buzzer_limit;
    int loaded_min_red, loaded_max_red, loaded_min_green, loaded_max_green, loaded_min_blue, loaded_max_blue;
    load_buzzer_and_rgb_limits(&loaded_buzzer_limit, &loaded_min_red, &loaded_max_red, &loaded_min_green, &loaded_max_green, &loaded_min_blue, &loaded_max_blue);

    // Log de los valores cargados
    ESP_LOGI("HTTP", "Loaded Buzzer Limit: %.2f, Loaded Min Red: %d, Loaded Max Red: %d", loaded_buzzer_limit, loaded_min_red, loaded_max_red);
    ESP_LOGI("HTTP", "Loaded Min Green: %d, Loaded Max Green: %d, Loaded Min Blue: %d, Loaded Max Blue: %d", loaded_min_green, loaded_max_green, loaded_min_blue, loaded_max_blue);

    // Enviar respuesta de éxito
    httpd_resp_sendstr(req, "Settings saved and verified successfully!");

    // Liberar el objeto JSON
    cJSON_Delete(json);

    return ESP_OK;
}


static void log_error_if_nonzero(const char *message, int error_code)
{
    if (error_code != 0) {
        ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
    }
}




/**
 * HTTP server monitor task used to track events of the HTTP server
 * @param pvParameters parameter which can be passed to the task.
 */
static void http_server_monitor(void *parameter)
{
	http_server_queue_message_t msg;

	for (;;)
	{
		if (xQueueReceive(http_server_monitor_queue_handle, &msg, portMAX_DELAY))
		{
			switch (msg.msgID)
			{
				case HTTP_MSG_WIFI_CONNECT_INIT:
					ESP_LOGI(TAG, "HTTP_MSG_WIFI_CONNECT_INIT");
					
					g_wifi_connect_status = HTTP_WIFI_STATUS_CONNECTING;

					break;

				case HTTP_MSG_WIFI_CONNECT_SUCCESS:
					ESP_LOGI(TAG, "HTTP_MSG_WIFI_CONNECT_SUCCESS");

					g_wifi_connect_status = HTTP_WIFI_STATUS_CONNECT_SUCCESS;
					//mqtt_app_start();
					break;

				case HTTP_MSG_WIFI_CONNECT_FAIL:
					ESP_LOGI(TAG, "HTTP_MSG_WIFI_CONNECT_FAIL");

					g_wifi_connect_status = HTTP_WIFI_STATUS_CONNECT_FAILED;

					break;

				case HTTP_MSG_OTA_UPDATE_SUCCESSFUL:
					ESP_LOGI(TAG, "HTTP_MSG_OTA_UPDATE_SUCCESSFUL");
					g_fw_update_status = OTA_UPDATE_SUCCESSFUL;
					//http_server_fw_update_reset_timer();

					break;

				case HTTP_MSG_OTA_UPDATE_FAILED:
					ESP_LOGI(TAG, "HTTP_MSG_OTA_UPDATE_FAILED");
					g_fw_update_status = OTA_UPDATE_FAILED;

					break;

				default:
					break;
			}
		}
	}
}

/**
 * Jquery get handler is requested when accessing the web page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_jquery_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "Jquery requested");

	httpd_resp_set_type(req, "application/javascript");
	httpd_resp_send(req, (const char *)jquery_3_3_1_min_js_start, jquery_3_3_1_min_js_end - jquery_3_3_1_min_js_start);

	return ESP_OK;
}

/**
 * Sends the index.html page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_index_html_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "index.html requested");

	httpd_resp_set_type(req, "text/html");
	httpd_resp_send(req, (const char *)index_html_start, index_html_end - index_html_start);

	return ESP_OK;
}

/**
 * app.css get handler is requested when accessing the web page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_app_css_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "app.css requested");

	httpd_resp_set_type(req, "text/css");
	httpd_resp_send(req, (const char *)app_css_start, app_css_end - app_css_start);

	return ESP_OK;
}

/**
 * app.js get handler is requested when accessing the web page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_app_js_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "app.js requested");

	httpd_resp_set_type(req, "application/javascript");
	httpd_resp_send(req, (const char *)app_js_start, app_js_end - app_js_start);

	return ESP_OK;
}

/**
 * Sends the .ico (icon) file when accessing the web page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_favicon_ico_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "favicon.ico requested");

	httpd_resp_set_type(req, "image/x-icon");
	httpd_resp_send(req, (const char *)favicon_ico_start, favicon_ico_end - favicon_ico_start);

	return ESP_OK;
}

/**
 * Receives the .bin file fia the web page and handles the firmware update
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK, otherwise ESP_FAIL if timeout occurs and the update cannot be started.
 */
esp_err_t http_server_OTA_update_handler(httpd_req_t *req)
{
	esp_ota_handle_t ota_handle;

	char ota_buff[1024];
	int content_length = req->content_len;
	int content_received = 0;
	int recv_len;
	bool is_req_body_started = false;
	bool flash_successful = false;

	const esp_partition_t *update_partition = esp_ota_get_next_update_partition(NULL);

	do
	{
		// Read the data for the request
		if ((recv_len = httpd_req_recv(req, ota_buff, MIN(content_length, sizeof(ota_buff)))) < 0)
		{
			// Check if timeout occurred
			if (recv_len == HTTPD_SOCK_ERR_TIMEOUT)
			{
				ESP_LOGI(TAG, "http_server_OTA_update_handler: Socket Timeout");
				continue; ///> Retry receiving if timeout occurred
			}
			ESP_LOGI(TAG, "http_server_OTA_update_handler: OTA other Error %d", recv_len);
			return ESP_FAIL;
		}
		printf("http_server_OTA_update_handler: OTA RX: %d of %d\r", content_received, content_length);

		// Is this the first data we are receiving
		// If so, it will have the information in the header that we need.
		if (!is_req_body_started)
		{
			is_req_body_started = true;

			// Get the location of the .bin file content (remove the web form data)
			char *body_start_p = strstr(ota_buff, "\r\n\r\n") + 4;
			int body_part_len = recv_len - (body_start_p - ota_buff);

			printf("http_server_OTA_update_handler: OTA file size: %d\r\n", content_length);

			esp_err_t err = esp_ota_begin(update_partition, OTA_SIZE_UNKNOWN, &ota_handle);
			if (err != ESP_OK)
			{
				printf("http_server_OTA_update_handler: Error with OTA begin, cancelling OTA\r\n");
				return ESP_FAIL;
			}
			else
			{
				printf("http_server_OTA_update_handler: Writing to partition subtype %d at offset 0x%lx\r\n", update_partition->subtype, update_partition->address);
			}

			// Write this first part of the data
			esp_ota_write(ota_handle, body_start_p, body_part_len);
			content_received += body_part_len;
		}
		else
		{
			// Write OTA data
			esp_ota_write(ota_handle, ota_buff, recv_len);
			content_received += recv_len;
		}

	} while (recv_len > 0 && content_received < content_length);

	if (esp_ota_end(ota_handle) == ESP_OK)
	{
		// Lets update the partition
		if (esp_ota_set_boot_partition(update_partition) == ESP_OK)
		{
			const esp_partition_t *boot_partition = esp_ota_get_boot_partition();
			ESP_LOGI(TAG, "http_server_OTA_update_handler: Next boot partition subtype %d at offset 0x%lx", boot_partition->subtype, boot_partition->address);
			flash_successful = true;
		}
		else
		{
			ESP_LOGI(TAG, "http_server_OTA_update_handler: FLASHED ERROR!!!");
		}
	}
	else
	{
		ESP_LOGI(TAG, "http_server_OTA_update_handler: esp_ota_end ERROR!!!");
	}

	// We won't update the global variables throughout the file, so send the message about the status
	if (flash_successful) { http_server_monitor_send_message(HTTP_MSG_OTA_UPDATE_SUCCESSFUL); } else { http_server_monitor_send_message(HTTP_MSG_OTA_UPDATE_FAILED); }

	return ESP_OK;
} 

/**
 * OTA status handler responds with the firmware update status after the OTA update is started
 * and responds with the compile time/date when the page is first requested
 * @param req HTTP request for which the uri needs to be handled
 * @return ESP_OK
 */
 esp_err_t http_server_OTA_status_handler(httpd_req_t *req)
{
	char otaJSON[100];

	ESP_LOGI(TAG, "OTAstatus requested");

	sprintf(otaJSON, "{\"ota_update_status\":%d,\"compile_time\":\"%s\",\"compile_date\":\"%s\"}", g_fw_update_status, __TIME__, __DATE__);

	httpd_resp_set_type(req, "application/json");
	httpd_resp_send(req, otaJSON, strlen(otaJSON));

	return ESP_OK;
}
 

/**
 * regchange.json handler is invoked after the "enviar registro" button is pressed
 * and handles receiving the data entered by the user
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */


/* static esp_err_t http_server_register_change_handler(httpd_req_t *req)
{
    size_t header_len;
    char* header_value;
    char* hour_str = NULL;
	char* reg_str = NULL;
    char* min_str = NULL;
	char* days = NULL;
    int content_length;

    ESP_LOGI(TAG, "/regchange.json requested");

    // Get the "Content-Length" header to determine the length of the request body
    header_len = httpd_req_get_hdr_value_len(req, "Content-Length");
    if (header_len <= 0) {
        // Content-Length header not found or invalid
        //httpd_resp_send_err(req, HTTP_STATUS_411_LENGTH_REQUIRED, "Content-Length header is missing or invalid");
        ESP_LOGI(TAG, "Content-Length header is missing or invalid");
        return ESP_FAIL;
    }

    // Allocate memory to store the header value
    header_value = (char*)malloc(header_len + 1);
    if (httpd_req_get_hdr_value_str(req, "Content-Length", header_value, header_len + 1) != ESP_OK) {
        // Failed to get Content-Length header value
        free(header_value);
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Failed to get Content-Length header value");
        ESP_LOGI(TAG, "Failed to get Content-Length header value");
        return ESP_FAIL;
    }

    // Convert the Content-Length header value to an integer
    content_length = atoi(header_value);
    free(header_value);

    if (content_length <= 0) {
        // Content length is not a valid positive integer
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid Content-Length value");
        ESP_LOGI(TAG, "Invalid Content-Length value");
        return ESP_FAIL;
    }

    // Allocate memory for the data buffer based on the content length
    char* data_buffer = (char*)malloc(content_length + 1);

    // Read the request body into the data buffer
    if (httpd_req_recv(req, data_buffer, content_length) <= 0) {
        // Handle error while receiving data
        free(data_buffer);
        //httpd_resp_send_err(req, HTTP_STATUS_INTERNAL_SERVER_ERROR, "Failed to receive request body");
        ESP_LOGI(TAG, "Failed to receive request body");
        return ESP_FAIL;
    }

    // Null-terminate the data buffer to treat it as a string
    data_buffer[content_length] = '\0';

    // Parse the received JSON data
    cJSON* root = cJSON_Parse(data_buffer);
    free(data_buffer);

    if (root == NULL) {
        // JSON parsing error
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid JSON data");
        ESP_LOGI(TAG, "Invalid JSON data");
        return ESP_FAIL;
    }

	cJSON* reg_number_json = cJSON_GetObjectItem(root, "selectedNumber");
    cJSON* hour_json = cJSON_GetObjectItem(root, "hours");
    cJSON* min_json = cJSON_GetObjectItem(root, "minutes");
	cJSON* selectedDays_json = cJSON_GetObjectItem(root, "selectedDays");
	
    if (hour_json == NULL || min_json == NULL || selectedDays_json == NULL|| !cJSON_IsString(hour_json) || !cJSON_IsString(min_json) || !cJSON_IsArray(selectedDays_json)) {
        cJSON_Delete(root);
        // Missing or invalid JSON fields
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Missing or invalid JSON data fields");
        ESP_LOGI(TAG, "Missing or invalid JSON data fields");
        return ESP_FAIL;
    }

    // Extract SSID and password from JSON
	reg_str = strdup(reg_number_json->valuestring);
    hour_str = strdup(hour_json->valuestring);
    min_str = strdup(min_json->valuestring);

    

	ESP_LOGI(TAG, "Received reg: %s", reg_str);
    ESP_LOGI(TAG, "Received hour: %s", hour_str);
    ESP_LOGI(TAG, "Received min: %s", min_str);
 
    
	char str_to_save[12];
	//str_to_save[11]=0x00;
	memset(str_to_save, 0x00, 12);
	
	if (cJSON_IsArray(selectedDays_json)) {
    cJSON* day_item;

    // Iterate over each element in the array
	
	
	//strcat(str_to_save, reg_str);
	strcat(str_to_save, hour_str);
	strcat(str_to_save, min_str);
    cJSON_ArrayForEach(day_item, selectedDays_json) {
        // Check if the array element is a string
        if (cJSON_IsString(day_item)) {
            const char* day_str = day_item->valuestring;
			strcat(str_to_save, day_str);
            // Perform actions with the day_str
            printf("Selected Day: %s\n", day_str);
        }
    }
	
	} else {
		printf("SelectedDays is not an array\n");
	}
	printf("%s\n", str_to_save);
	save_reg_data(atoi(reg_str), &str_to_save);
	update_register(atoi(reg_str));
	// Process the selected days array
   // cJSON* day_item;
    //cJSON_ArrayForEach(day_item, selectedDays_json) {
       // if (cJSON_IsString(day_item)) {
         //   const char* day_str = day_item->valuestring;
           // ESP_LOGI(TAG, "Selected Day: %s", day_str);

            // Perform any additional actions based on the selected day
            // ...

            // Release memory when no longer needed
        //}
		
    //}
	//free(day_item);

	//free(selectedDays_json);

	// Send a success response to the client
	// Cerrar la conexion
	free(reg_str);
	free(hour_str);
    free(min_str);
	cJSON_Delete(root);
    httpd_resp_set_hdr(req, "Connection", "close");
    httpd_resp_send(req, NULL, 0);
	

    return ESP_OK;
}
 */



/**
 * erasereg.json handler is invoked after the "enviar registro" button is pressed
 * and handles receiving the data entered by the user
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */


/* static esp_err_t http_server_register_erase_handler(httpd_req_t *req)
{
    size_t header_len;
    char* header_value;
    char* hour_str = NULL;
	char* reg_str = NULL;
    char* min_str = NULL;
	char* days = NULL;
    int content_length;

    ESP_LOGI(TAG, "/regerase.json requested");

    // Get the "Content-Length" header to determine the length of the request body
    header_len = httpd_req_get_hdr_value_len(req, "Content-Length");
    if (header_len <= 0) {
        // Content-Length header not found or invalid
        //httpd_resp_send_err(req, HTTP_STATUS_411_LENGTH_REQUIRED, "Content-Length header is missing or invalid");
        ESP_LOGI(TAG, "Content-Length header is missing or invalid");
        return ESP_FAIL;
    }

    // Allocate memory to store the header value
    header_value = (char*)malloc(header_len + 1);
    if (httpd_req_get_hdr_value_str(req, "Content-Length", header_value, header_len + 1) != ESP_OK) {
        // Failed to get Content-Length header value
        free(header_value);
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Failed to get Content-Length header value");
        ESP_LOGI(TAG, "Failed to get Content-Length header value");
        return ESP_FAIL;
    }

    // Convert the Content-Length header value to an integer
    content_length = atoi(header_value);
    free(header_value);

    if (content_length <= 0) {
        // Content length is not a valid positive integer
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid Content-Length value");
        ESP_LOGI(TAG, "Invalid Content-Length value");
        return ESP_FAIL;
    }

    // Allocate memory for the data buffer based on the content length
    char* data_buffer = (char*)malloc(content_length + 1);

    // Read the request body into the data buffer
    if (httpd_req_recv(req, data_buffer, content_length) <= 0) {
        // Handle error while receiving data
        free(data_buffer);
        //httpd_resp_send_err(req, HTTP_STATUS_INTERNAL_SERVER_ERROR, "Failed to receive request body");
        ESP_LOGI(TAG, "Failed to receive request body");
        return ESP_FAIL;
    }

    // Null-terminate the data buffer to treat it as a string
    data_buffer[content_length] = '\0';

    // Parse the received JSON data
    cJSON* root = cJSON_Parse(data_buffer);
    free(data_buffer);

    if (root == NULL) {
        // JSON parsing error
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid JSON data");
        ESP_LOGI(TAG, "Invalid JSON data");
        return ESP_FAIL;
    }

	cJSON* reg_number_json = cJSON_GetObjectItem(root, "selectedNumber");
	
    if (reg_number_json == NULL || !cJSON_IsString(reg_number_json) ) {
        cJSON_Delete(root);
        // Missing or invalid JSON fields
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Missing or invalid JSON data fields");
        ESP_LOGI(TAG, "Missing or invalid JSON data fields");
        return ESP_FAIL;
    }


	reg_str = strdup(reg_number_json->valuestring);
    

	ESP_LOGI(TAG, "received reg: %s", reg_str);

 
    
	char str_to_save[12];
	//str_to_save[11]=0x00;
	memset(str_to_save, 0x00, 12);
	


    // Iterate over each element in the array
	
	
	//strcat(str_to_save, reg_str);
	strcat(str_to_save, "99");
	strcat(str_to_save, "99");
	strcat(str_to_save, "0000000");
    
	printf("%s\n", str_to_save);
	save_reg_data(atoi(reg_str), &str_to_save);
	update_register(atoi(reg_str));
	// Process the selected days array
   // cJSON* day_item;
    //cJSON_ArrayForEach(day_item, selectedDays_json) {
       // if (cJSON_IsString(day_item)) {
         //   const char* day_str = day_item->valuestring;
           // ESP_LOGI(TAG, "Selected Day: %s", day_str);

            // Perform any additional actions based on the selected day
            // ...

            // Release memory when no longer needed
        //}
		
    //}
	//free(day_item);

	//free(selectedDays_json);

	// Send a success response to the client
	// Cerrar la conexion
	free(reg_str);	
	cJSON_Delete(root);
    httpd_resp_set_hdr(req, "Connection", "close");
    httpd_resp_send(req, NULL, 0);
	

    return ESP_OK;
}

 */




/**
 * wifiConnect.json handler is invoked after the connect button is pressed
 * and handles receiving the SSID and password entered by the user
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */


static esp_err_t http_server_wifi_connect_json_handler(httpd_req_t *req)
{
    size_t header_len;
    char* header_value;
    char* ssid_str = NULL;
    char* pass_str = NULL;
    int content_length;

    ESP_LOGI(TAG, "/wifiConnect.json requested");

    // Get the "Content-Length" header to determine the length of the request body
    header_len = httpd_req_get_hdr_value_len(req, "Content-Length");
    if (header_len <= 0) {
        // Content-Length header not found or invalid
        //httpd_resp_send_err(req, HTTP_STATUS_411_LENGTH_REQUIRED, "Content-Length header is missing or invalid");
        ESP_LOGI(TAG, "Content-Length header is missing or invalid");
        return ESP_FAIL;
    }

    // Allocate memory to store the header value
    header_value = (char*)malloc(header_len + 1);
    if (httpd_req_get_hdr_value_str(req, "Content-Length", header_value, header_len + 1) != ESP_OK) {
        // Failed to get Content-Length header value
        free(header_value);
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Failed to get Content-Length header value");
        ESP_LOGI(TAG, "Failed to get Content-Length header value");
        return ESP_FAIL;
    }

    // Convert the Content-Length header value to an integer
    content_length = atoi(header_value);
    free(header_value);

    if (content_length <= 0) {
        // Content length is not a valid positive integer
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid Content-Length value");
        ESP_LOGI(TAG, "Invalid Content-Length value");
        return ESP_FAIL;
    }

    // Allocate memory for the data buffer based on the content length
    char* data_buffer = (char*)malloc(content_length + 1);

    // Read the request body into the data buffer
    if (httpd_req_recv(req, data_buffer, content_length) <= 0) {
        // Handle error while receiving data
        free(data_buffer);
        //httpd_resp_send_err(req, HTTP_STATUS_INTERNAL_SERVER_ERROR, "Failed to receive request body");
        ESP_LOGI(TAG, "Failed to receive request body");
        return ESP_FAIL;
    }

    // Null-terminate the data buffer to treat it as a string
    data_buffer[content_length] = '\0';

    // Parse the received JSON data
    cJSON* root = cJSON_Parse(data_buffer);
    free(data_buffer);

    if (root == NULL) {
        // JSON parsing error
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Invalid JSON data");
        ESP_LOGI(TAG, "Invalid JSON data");
        return ESP_FAIL;
    }

    cJSON* ssid_json = cJSON_GetObjectItem(root, "selectedSSID");
    cJSON* pwd_json = cJSON_GetObjectItem(root, "pwd");

    if (ssid_json == NULL || pwd_json == NULL || !cJSON_IsString(ssid_json) || !cJSON_IsString(pwd_json)) {
        cJSON_Delete(root);
        // Missing or invalid JSON fields
        //httpd_resp_send_err(req, HTTP_STATUS_BAD_REQUEST, "Missing or invalid JSON data fields");
        ESP_LOGI(TAG, "Missing or invalid JSON data fields");
        return ESP_FAIL;
    }

    // Extract SSID and password from JSON
    ssid_str = strdup(ssid_json->valuestring);
    pass_str = strdup(pwd_json->valuestring);

    cJSON_Delete(root);

    // Now, you have the SSID and password in ssid_str and pass_str
    ESP_LOGI(TAG, "Received SSID: %s", ssid_str);
    ESP_LOGI(TAG, "Received Password: %s", pass_str);

    // Update the Wifi networks configuration and let the wifi application know
    wifi_config_t* wifi_config = wifi_app_get_wifi_config();
	memset(wifi_config, 0x00, sizeof(wifi_config_t));
    //memset(wifi_config->sta.ssid, 0x00, sizeof(wifi_config->sta.ssid));
	//memset(wifi_config->sta.password, 0x00, sizeof(wifi_config->sta.password));
    memcpy(wifi_config->sta.ssid, ssid_str, strlen(ssid_str));
    memcpy(wifi_config->sta.password, pass_str, strlen(pass_str));
	save_wifi_credentials(ssid_str, pass_str);
	esp_wifi_disconnect();
    //wifi_app_send_message(WIFI_APP_MSG_CONNECTING_FROM_HTTP_SERVER); // if doesn't work this need to be checked
	connect_to_wifi();


    free(ssid_str);
    free(pass_str);

    return ESP_OK;
}


/**
 * wifiConnectStatus handler updates the connection status for the web page.
 * @param req HTTP request for which the uri needs to be handled.
 * @return ESP_OK
 */
static esp_err_t http_server_wifi_connect_status_json_handler(httpd_req_t *req)
{
	ESP_LOGI(TAG, "/wifiConnectStatus requested");

	char statusJSON[100];

	sprintf(statusJSON, "{\"wifi_connect_status\":%d}", g_wifi_connect_status);

	httpd_resp_set_type(req, "application/json");
	httpd_resp_send(req, statusJSON, strlen(statusJSON));

	return ESP_OK;
}

/**
 * Sets up the default httpd server configuration.
 * @return http server instance handle if successful, NULL otherwise.
 */
static httpd_handle_t http_server_configure(void)
{
	// Generate the default configuration
	httpd_config_t config = HTTPD_DEFAULT_CONFIG();
	// Create the message queue
	http_server_monitor_queue_handle = xQueueCreate(3, sizeof(http_server_queue_message_t));

	// Create HTTP server monitor task
	xTaskCreatePinnedToCore(&http_server_monitor, "http_server_monitor", HTTP_SERVER_MONITOR_STACK_SIZE, NULL, HTTP_SERVER_MONITOR_PRIORITY, &task_http_server_monitor, HTTP_SERVER_MONITOR_CORE_ID);

	

	// The core that the HTTP server will run on
	config.core_id = HTTP_SERVER_TASK_CORE_ID;

	// Adjust the default priority to 1 less than the wifi application task
	config.task_priority = HTTP_SERVER_TASK_PRIORITY;

	// Bump up the stack size (default is 4096)
	config.stack_size = HTTP_SERVER_TASK_STACK_SIZE;

	// Increase uri handlers
	config.max_uri_handlers = 20;

	// Increase the timeout limits
	config.recv_wait_timeout = 10;
	config.send_wait_timeout = 10;

	ESP_LOGI(TAG,
			"http_server_configure: Starting server on port: '%d' with task priority: '%d'",
			config.server_port,
			config.task_priority);

	// Start the httpd server
	if (httpd_start(&http_server_handle, &config) == ESP_OK)
	{
		ESP_LOGI(TAG, "http_server_configure: Registering URI handlers");

		// register query handler
		httpd_uri_t jquery_js = {
				.uri = "/jquery-3.3.1.min.js",
				.method = HTTP_GET,
				.handler = http_server_jquery_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &jquery_js);

		// register index.html handler
		httpd_uri_t index_html = {
				.uri = "/",
				.method = HTTP_GET,
				.handler = http_server_index_html_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &index_html);

		// register app.css handler
		httpd_uri_t app_css = {
				.uri = "/app.css",
				.method = HTTP_GET,
				.handler = http_server_app_css_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &app_css);

		// register app.js handler
		httpd_uri_t app_js = {
				.uri = "/app.js",
				.method = HTTP_GET,
				.handler = http_server_app_js_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &app_js);

		// register favicon.ico handler
		httpd_uri_t favicon_ico = {
				.uri = "/favicon.ico",
				.method = HTTP_GET,
				.handler = http_server_favicon_ico_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &favicon_ico);

		httpd_uri_t toogle_led = {
				.uri = "/toogle_led.json",
				.method = HTTP_POST,
				.handler = http_server_toogle_led_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &toogle_led );


		// register wifiConnect.json handler
		httpd_uri_t wifi_connect_json = {
				.uri = "/wifiConnect.json",
				.method = HTTP_POST,
				.handler = http_server_wifi_connect_json_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &wifi_connect_json);
		

		// register OTAupdate handler
		httpd_uri_t OTA_update = {
				.uri = "/OTAupdate",
				.method = HTTP_POST,
				.handler = http_server_OTA_update_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &OTA_update);

		// register OTAstatus handler
		httpd_uri_t OTA_status = {
				.uri = "/OTAstatus",
				.method = HTTP_POST,
				.handler = http_server_OTA_status_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &OTA_status);

		// register OTAstatus handler
/* 		httpd_uri_t register_change = {
				.uri = "/regchange.json",
				.method = HTTP_POST,
				.handler = http_server_register_change_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &register_change);

		// register erase handler
		httpd_uri_t register_erase = {
				.uri = "/regerase.json",
				.method = HTTP_POST,
				.handler = http_server_register_erase_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &register_erase);
		
 */
		 //register dhtSensor.json handler
		httpd_uri_t dht_sensor_json = {
				.uri = "/dhtSensor.json",
				.method = HTTP_GET,
				.handler = http_server_get_ntc_sensor_readings_json_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &dht_sensor_json);

		// register wifiConnectStatus.json handler
		httpd_uri_t wifi_connect_status_json = {
				.uri = "/wifiConnectStatus",
				.method = HTTP_POST,
				.handler = http_server_wifi_connect_status_json_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &wifi_connect_status_json);

/* 		httpd_uri_t read_range_uri = {
				.uri = "/readreg.json",
				.method = HTTP_POST,
				.handler = http_server_read_register_handler,
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &read_range_uri );
 */

		httpd_uri_t set_rgb = {
				.uri = "/set_rgb",          // URI que manejará el cambio de color
				.method = HTTP_POST,        // Método POST
				.handler = rgb_led_set_handler, // Función manejadora
				.user_ctx = NULL
		};
		httpd_register_uri_handler(http_server_handle, &set_rgb);

		
         httpd_uri_t set_rgb_range_uri = {
        .uri = "/setRGBRange.json",       // La URI que coincidirá con tu solicitud POST
        .method = HTTP_POST,
        .handler = http_server_set_rgb_range_handler,
        .user_ctx = NULL
        };
        httpd_register_uri_handler(http_server_handle, &set_rgb_range_uri);
	
	
        httpd_uri_t save_default_uri = {
        .uri       = "/saveDefaultSettings",
        .method    = HTTP_POST,
        .handler   = save_buzzer_and_rgb_limits_handler,
        .user_ctx  = NULL
        };
        httpd_register_uri_handler(http_server_handle, &save_default_uri);

        httpd_uri_t set_buffer_intensity = {
        .uri = "/setBuzzerIntensity.json",
        .method = HTTP_POST,
        .handler = http_server_set_buffer_intensity_handler,
        .user_ctx = NULL
        };
        httpd_register_uri_handler(http_server_handle, &set_buffer_intensity);

        httpd_uri_t set_buffer_limit = {
        .uri = "/saveBuzzerLimit.json",
        .method = HTTP_POST,
        .handler = http_server_set_buzzer_limit_handler,
        .user_ctx = NULL
        };
        httpd_register_uri_handler(http_server_handle, &set_buffer_limit);

        httpd_uri_t set_fan_limits_uri = {
        .uri       = "/setFanPwmLimits.json",   // URI para los límites
        .method    = HTTP_POST,
        .handler   = http_server_set_fan_limits_handler,
        .user_ctx  = NULL
        };
        httpd_register_uri_handler(http_server_handle, &set_fan_limits_uri);

        // Registrar el handler para mostrar el PWM
        httpd_uri_t get_fan_pwm_uri = {
        .uri       = "/getFanPwmValue.json",   // URI para mostrar el PWM
        .method    = HTTP_GET,
        .handler   = http_server_get_fan_pwm_handler,
        .user_ctx  = NULL
        };
        httpd_register_uri_handler(http_server_handle, &get_fan_pwm_uri); 

		return http_server_handle;
	}

	return NULL;
}

void http_server_start(void)
{
	if (http_server_handle == NULL)
	{
		http_server_handle = http_server_configure();
	}

}

void http_server_stop(void)
{
	if (http_server_handle)
	{
		httpd_stop(http_server_handle);
		ESP_LOGI(TAG, "http_server_stop: stopping HTTP server");
		http_server_handle = NULL;
	}
	if (task_http_server_monitor)
	{
		vTaskDelete(task_http_server_monitor);
		ESP_LOGI(TAG, "http_server_stop: stopping HTTP server monitor");
		task_http_server_monitor = NULL;
	}
}

BaseType_t http_server_monitor_send_message(http_server_message_e msgID)
{
	http_server_queue_message_t msg;
	msg.msgID = msgID;
	return xQueueSend(http_server_monitor_queue_handle, &msg, portMAX_DELAY);
}

void http_server_fw_update_reset_callback(void *arg)
{
	ESP_LOGI(TAG, "http_server_fw_update_reset_callback: Timer timed-out, restarting the device");
	esp_restart();
}

























