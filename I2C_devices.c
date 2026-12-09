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
//definitions for the I2C pins and device addresses
#define I2C_SDA_PIN GPIO_NUM_38
#define I2C_SCL_PIN GPIO_NUM_37
#define MPU6050_I2C_ADDRESS 0x68
#define MPU6050_ACCEL_XOUT_H 0x3B
#define LCD1602_I2C_ADDRESS 0x27
#define LCD1602_BACKLIGHT 0x08
#define LCD1602_ENABLE 0x04
#define LCD1602_REGISTER_SELECT 0x01
//LCD functions
static const char *TAG = "MPU6050";
static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t mpu6050;
static i2c_master_dev_handle_t lcd1602;

static esp_err_t lcd_expander_write(uint8_t value);

//function to write 4 bits  to the LCD with register select
static esp_err_t lcd_write_nibble(uint8_t nibble, uint8_t register_select)
{
    //output byte (includes backlight, register select, and enable bits) to the LCD
    uint8_t value = (nibble & 0xF0) | LCD1602_BACKLIGHT | register_select | LCD1602_ENABLE;
    //send byte to I2C expander and wait for the LCD to latch
    ESP_RETURN_ON_ERROR(lcd_expander_write(value), TAG, "LCD write failed");
    vTaskDelay(pdMS_TO_TICKS(1));
    
    //clear the enable bit to complete write operation
    value &= (uint8_t)~LCD1602_ENABLE;
    //send updated byte and wait for the LCD to latch
    ESP_RETURN_ON_ERROR(lcd_expander_write(value), TAG, "LCD write failed");
    vTaskDelay(pdMS_TO_TICKS(1));
    //return ok if write operation was successful
    return ESP_OK;
}

 //function to write a byte to the LCD's PCF8574 with I2C
static esp_err_t lcd_expander_write(uint8_t value)
{
    //send one control/data byte to the LCD's PCF8574
    return i2c_master_transmit(lcd1602, &value, 1, 1000);
}

//this function sends the full byte to the LCD by sending the high nibble (4 bits) and then the low nibble after
static esp_err_t lcd_write_byte(uint8_t value, uint8_t register_select){
    ESP_RETURN_ON_ERROR(lcd_write_nibble(value & 0xF0, register_select), TAG,
                        "LCD high-nibble write failed");
    return lcd_write_nibble((uint8_t)(value << 4), register_select);}

    //this function sends a command to the LCD screen
static esp_err_t lcd_command(uint8_t command){
    //send command to LCD 
    ESP_RETURN_ON_ERROR(lcd_write_byte(command, 0), TAG, "LCD command failed");
    //0x01 = clear display, 0x02 = return home
    if (command == 0x01 || command == 0x02) {
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    //return ok if command was successful
    return ESP_OK;}
    
    //this function writes a string to the LCD one character at a time
static esp_err_t lcd_write_text(const char *text){ //const char *text is the pointer for the string
    while (*text != '\0') { //goes through every character of the string until it reaches '\0' (null terminator)
        ESP_RETURN_ON_ERROR(lcd_write_byte((uint8_t)*text++, LCD1602_REGISTER_SELECT), TAG, //write the character to LCD
                            "LCD character write failed");
    }
    return ESP_OK;}

    //this function displays two lines of text on the LCD, each line overwrites the previous one
esp_err_t lcd_show_message(const char *line1, const char *line2){
    char padded_line[17];
    //pad each row to overwrite characters left by the previous message.
    ESP_RETURN_ON_ERROR(lcd_command(0x80), TAG, "LCD cursor positioning failed");
    snprintf(padded_line, sizeof(padded_line), "%-16.16s", line1);
    ESP_RETURN_ON_ERROR(lcd_write_text(padded_line), TAG, "LCD first-line write failed");

    ESP_RETURN_ON_ERROR(lcd_command(0xC0), TAG, "LCD cursor positioning failed");
    snprintf(padded_line, sizeof(padded_line), "%-16.16s", line2);
    return lcd_write_text(padded_line);}

    //this function initializes the LCD1602 display with I2C
esp_err_t setup_lcd1602(void){
    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = LCD1602_I2C_ADDRESS,
        .scl_speed_hz = 100000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(i2c_bus, &device_config, &lcd1602), TAG,
                        "LCD1602 I2C device init failed");

    //reset the LCD into 4-bit mode before configuring its display.
    vTaskDelay(pdMS_TO_TICKS(50));
    ESP_RETURN_ON_ERROR(lcd_expander_write(LCD1602_BACKLIGHT), TAG, "LCD initialization failed");
    vTaskDelay(pdMS_TO_TICKS(5));
    ESP_RETURN_ON_ERROR(lcd_write_nibble(0x30, 0), TAG, "LCD initialization failed");
    vTaskDelay(pdMS_TO_TICKS(5));
    ESP_RETURN_ON_ERROR(lcd_write_nibble(0x30, 0), TAG, "LCD initialization failed");
    vTaskDelay(pdMS_TO_TICKS(1));
    ESP_RETURN_ON_ERROR(lcd_write_nibble(0x30, 0), TAG, "LCD initialization failed");
    ESP_RETURN_ON_ERROR(lcd_write_nibble(0x20, 0), TAG, "LCD initialization failed");
    ESP_RETURN_ON_ERROR(lcd_command(0x28), TAG, "LCD function-set command failed");
    ESP_RETURN_ON_ERROR(lcd_command(0x0C), TAG, "LCD display-on command failed");
    ESP_RETURN_ON_ERROR(lcd_command(0x06), TAG, "LCD entry-mode command failed");
    ESP_RETURN_ON_ERROR(lcd_command(0x01), TAG, "LCD clear command failed");

    ESP_LOGI(TAG, "LCD1602 initialized at I2C address 0x%02X", LCD1602_I2C_ADDRESS);
    return ESP_OK;}

    esp_err_t setup_mpu6050(void){
    //create the shared I2C bus used by both the MPU6050 and LCD.
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &i2c_bus), TAG, "I2C bus init failed");

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MPU6050_I2C_ADDRESS,
        .scl_speed_hz = 100000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(i2c_bus, &device_config, &mpu6050), TAG,
                        "MPU6050 I2C device init failed");

    // Confirm the connected device is an MPU6050.
    uint8_t reg = 0x75;
    uint8_t device_id;
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(mpu6050, &reg, 1, &device_id, 1, 1000),
                        TAG, "MPU6050 WHO_AM_I read failed");
    if (device_id != MPU6050_I2C_ADDRESS) {
        ESP_LOGE(TAG, "Unexpected WHO_AM_I value: 0x%02X", device_id);
        return ESP_ERR_INVALID_RESPONSE;
    }

    const uint8_t wake_command[] = {0x6B, 0x00};
    ESP_RETURN_ON_ERROR(i2c_master_transmit(mpu6050, wake_command, sizeof(wake_command), 1000),
                        TAG, "MPU6050 wake failed");

    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "Initialized on SDA GPIO%d, SCL GPIO%d (address 0x%02X)",
             I2C_SDA_PIN, I2C_SCL_PIN, MPU6050_I2C_ADDRESS);
    return ESP_OK;}

    esp_err_t read_mpu6050(int16_t *accel_x, int16_t *accel_y, int16_t *accel_z,
                              int16_t *gyro_x, int16_t *gyro_y, int16_t *gyro_z,
                              int16_t *temperature)
{
    // Read the contiguous accelerometer, temperature, and gyroscope registers.
    uint8_t reg = MPU6050_ACCEL_XOUT_H;
    uint8_t data[14];
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(mpu6050, &reg, 1, data, sizeof(data), 1000),
                        TAG, "MPU6050 sensor read failed");

    // Sensor values are stored as high byte followed by low byte.
    *accel_x = (int16_t)((data[0] << 8) | data[1]);
    *accel_y = (int16_t)((data[2] << 8) | data[3]);
    *accel_z = (int16_t)((data[4] << 8) | data[5]);
    *temperature = (int16_t)((data[6] << 8) | data[7]);
    *gyro_x = (int16_t)((data[8] << 8) | data[9]);
    *gyro_y = (int16_t)((data[10] << 8) | data[11]);
    *gyro_z = (int16_t)((data[12] << 8) | data[13]);
    return ESP_OK;}