#ifndef NTC_H
#define NTC_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "driver/gpio.h" //Librería para configurar los GPIO
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"         //librería para poder imprimir texto con colores diferentes
#include "freertos/timers.h" //Librería para configurar los timers

#include "driver/adc.h"      //Librería para configurar el ADC
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/uart.h"

#define NTC_PIN ADC1_CHANNEL_7 //Pin 35
#define ledUART 2
#define ledB 4
#define ledG 16
#define ledR 18
#define SIZE_BUFFER_TASK 1024 * 2 // valor de espacio de memoria para las tareas (si se pone un valor muy pequeño se va a reiniciar el uC)
#define Delay_Task_Switch_LED 1000
#define R_FIXED 100000
#define R0_NTC 100000
#define Beta 4190
#define Temp0 298.15
#define Vol_REF 3.3
#define UART_NUM UART_NUM_2
#define BUF_SIZE 1024


#define Init_Min_ledG 20
#define Init_Max_ledG 22
#define Init_Min_ledR 23
#define Init_Max_ledR 26
#define Init_Min_ledB 27
#define Init_Max_ledB 30


extern SemaphoreHandle_t xMutex;

typedef struct
{
    char *key;
    int value;
} Dict_set_values;

static const char *tag_task = "Task";

/* extern QueueHandle_t uart_queue = 0;
extern QueueHandle_t Set_values_queue = 0; */


// Prototipado de funciones
esp_err_t init_led(void);
esp_err_t set_timer(void);
esp_err_t set_adc(void);
esp_err_t create_task(void);
esp_err_t init_uart(void);
void get_ADC(void *pvParameters);
void switch_LED(void *pvParameters);
void uart_task(void *pvParameters);
void adc_init_wifi_connected(void);

#endif