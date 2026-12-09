//libraries and header files
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include "I2C_devices.h"
#include "io_hal.h"

/*This function initializes the GPIO pins for the keypad 
Parameters: None
Return type: None */
void setup_gpio(void){
    //drive one keypad column at a time and read row inputs
    for (int i = 0; i < COLS; i++)
    {
    ESP_ERROR_CHECK(gpio_set_direction(colPins[i], GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(colPins[i], 1));
    }

    for (int i = 0; i < ROWS; i++)
    {
    ESP_ERROR_CHECK(gpio_set_direction(scanRowPins[i], GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(scanRowPins[i], GPIO_PULLUP_ONLY));
    }}

/*This function scans the keypad and returns the pressed key
Parameters: None
Return type: The pressed key as a character */
char scan_keypad(void){
    //scan each column and debounce a pressed key before returning it.
    for (int c = 0; c < COLS; c++) {
        ESP_ERROR_CHECK(gpio_set_level(colPins[c], 1));
    }
    for (int c = 0; c < COLS; c++) {
        ESP_ERROR_CHECK(gpio_set_level(colPins[c], 0));
        vTaskDelay(pdMS_TO_TICKS(5));

        for (int r = 0; r < ROWS; r++) {
            if (gpio_get_level(scanRowPins[r]) == 0) {
                vTaskDelay(pdMS_TO_TICKS(30));
                if (gpio_get_level(scanRowPins[r]) == 0) {
                    while (gpio_get_level(scanRowPins[r]) == 0) {
                        vTaskDelay(pdMS_TO_TICKS(10));
                    }

                    ESP_ERROR_CHECK(gpio_set_level(colPins[c], 1));
                    return keys[r][c];
                }
            }
        }
        ESP_ERROR_CHECK(gpio_set_level(colPins[c], 1));
    }
    return '\0';
}