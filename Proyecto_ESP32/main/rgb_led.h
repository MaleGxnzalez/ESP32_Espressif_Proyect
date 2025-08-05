/*
 * rgb_led.h
 *
 *  Created on: Oct 11, 2021
 *      Author: kjagu
 */

#ifndef MAIN_RGB_LED_H_
#define MAIN_RGB_LED_H_

// RGB LED GPIOs
#define RGB_LED_RED_GPIO		21
#define RGB_LED_GREEN_GPIO		22
#define RGB_LED_BLUE_GPIO		23

// RGB LED color mix channels
#define RGB_LED_CHANNEL_NUM		3

extern int Max_ledR;
extern int Min_ledR;
extern int Max_ledG;
extern int Min_ledG;
extern int Max_ledB;
extern int Min_ledB;
// RGB LED configuration
typedef struct
{
	int channel;
	int gpio;
	int mode;
	int timer_index;
} ledc_info_t;

typedef struct {
    int min_red;
    int max_red;
    int min_green;
    int max_green;
    int min_blue;
    int max_blue;
} rgb_limits_t;

// ledc_info_t ledc_ch[RGB_LED_CHANNEL_NUM]; Move this declaration to the top of rgb_led.c to avoid linker errors

/**
 * Color to indicate WiFi application has started.
 */

void rgb_led_pwm_init(void);
void rgb_led_set_color(uint8_t red, uint8_t green, uint8_t blue);
void switch_LED_task(void *pvParameters);




#endif /* MAIN_RGB_LED_H_ */
