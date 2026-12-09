#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "I2C_devices.h"
#include "io_hal.h"

static const char *TAG = "MAIN";

//MAIN-----------------------------------------------------------------------------------------------------------------------------------------
void app_main(void){
    ESP_ERROR_CHECK(setup_mpu6050());
    ESP_ERROR_CHECK(setup_lcd1602());

    char keycode[5];
    int index = 0;
    ESP_ERROR_CHECK(gpio_set_direction(BLED, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(GLED, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_direction(RLED, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(BLED, 0));
    ESP_ERROR_CHECK(gpio_set_level(GLED, 1));
    ESP_ERROR_CHECK(gpio_set_level(RLED, 1));

    setup_gpio();
    ESP_ERROR_CHECK(lcd_show_message("Enter password:", "Code:"));
    printf("Enter Key Code:\n");
 
    while (1) {
        char key = scan_keypad();
        if (key != '\0') {
            printf("*\n");
            keycode[index++] = key;
            // Show asterisks instead of exposing the entered password.
            char masked_code[5];
            memset(masked_code, '*', index);
            masked_code[index] = '\0';
            char code_line[17];
            snprintf(code_line, sizeof(code_line), "Code:%s", masked_code);
            ESP_ERROR_CHECK(lcd_show_message("Enter password:", code_line));

            // Check the password after all four keys have been entered.
            if (index == 4) {
                keycode[4] = '\0';

                if (strcmp(keycode, "1234") == 0) {
                    printf("ACCESS GRANTED!\n");
                    ESP_ERROR_CHECK(lcd_show_message("ACCESS GRANTED", "Reading sensors"));
                    ESP_ERROR_CHECK(gpio_set_level(GLED, 0));
                    ESP_ERROR_CHECK(gpio_set_level(BLED, 1));

                    int16_t accel_x, accel_y, accel_z;
                    int16_t gyro_x, gyro_y, gyro_z, temperature;
                    esp_err_t err = read_mpu6050(&accel_x, &accel_y, &accel_z,
                                                 &gyro_x, &gyro_y, &gyro_z,
                                                 &temperature);
                    if (err == ESP_OK) {
                        // Keep each sensor page on screen for three seconds.
                        char line1[17];
                        char line2[17];
                        snprintf(line1, sizeof(line1), "GYRO X%d", gyro_x);
                        snprintf(line2, sizeof(line2), "Y%d Z%d", gyro_y, gyro_z);
                        ESP_ERROR_CHECK(lcd_show_message(line1, line2));
                        ESP_LOGI(TAG, "Gyroscope: X=%d Y=%d Z=%d",
                                 gyro_x, gyro_y, gyro_z);
                        vTaskDelay(pdMS_TO_TICKS(3000));

                        snprintf(line1, sizeof(line1), "ACCEL X%d", accel_x);
                        snprintf(line2, sizeof(line2), "Y%d Z%d", accel_y, accel_z);
                        ESP_ERROR_CHECK(lcd_show_message(line1, line2));
                        ESP_LOGI(TAG, "Accelerometer: X=%d Y=%d Z=%d",
                                 accel_x, accel_y, accel_z);
                        vTaskDelay(pdMS_TO_TICKS(3000));

                        snprintf(line2, sizeof(line2), "%.2f C",
                                 (float)temperature / 340.0f + 36.53f);
                        ESP_ERROR_CHECK(lcd_show_message("TEMPERATURE", line2));
                        ESP_LOGI(TAG, "Temperature: %.2f C",
                                 (float)temperature / 340.0f + 36.53f);
                        vTaskDelay(pdMS_TO_TICKS(3000));
                    } else {
                        ESP_LOGE(TAG, "Failed to read sensor data: %s", esp_err_to_name(err));
                        ESP_ERROR_CHECK(lcd_show_message("SENSOR READ", "FAILED"));
                        vTaskDelay(pdMS_TO_TICKS(2000));
                    }

                    ESP_ERROR_CHECK(gpio_set_level(GLED, 1));
                    ESP_ERROR_CHECK(gpio_set_level(BLED, 0));
                } else {
                    printf("ACCESS DENIED!\n");
                    ESP_ERROR_CHECK(lcd_show_message("ACCESS DENIED", "Try again"));
                    ESP_ERROR_CHECK(gpio_set_level(RLED, 0));
                    ESP_ERROR_CHECK(gpio_set_level(BLED, 1));
                    vTaskDelay(pdMS_TO_TICKS(2000));
                    ESP_ERROR_CHECK(gpio_set_level(RLED, 1));
                    ESP_ERROR_CHECK(gpio_set_level(BLED, 0));
                }

                index = 0;
                ESP_ERROR_CHECK(lcd_show_message("Enter password:", "Code:"));
                printf("Enter Key Code:\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
//-----------------------------------------------------------------------------------------------------------------------------------------------
