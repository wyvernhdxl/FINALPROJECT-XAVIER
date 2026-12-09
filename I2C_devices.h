#ifndef I2C_DEVICES_H
#define I2C_DEVICES_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t setup_mpu6050(void);
esp_err_t setup_lcd1602(void);
esp_err_t lcd_show_message(const char *line1, const char *line2);
esp_err_t read_mpu6050(int16_t *accel_x, int16_t *accel_y, int16_t *accel_z,
                       int16_t *gyro_x, int16_t *gyro_y, int16_t *gyro_z,
                       int16_t *temperature);

#endif  