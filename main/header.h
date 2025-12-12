#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "driver/ledc.h"
#include <math.h>
#include <inttypes.h>
#include "driver/i2c.h"
#include "esp_log.h"
#include <esp_timer.h>
#include <stdarg.h>

// Keypad setup
#define ROWS 4
#define COLS 4

// GPIO pins for keypad rows and columns
extern int scanRowPins[ROWS];
extern int colPins[COLS];

// Keypad layout
extern char keys[ROWS][COLS];

// GPIO pins for LEDs
#define Green_LED 6
#define Red_LED 7

// I2C setup  for MPU6050
#define I2C_MASTER_SCL_IO 18
#define I2C_MASTER_SDA_IO 19
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 400000
#define I2C_MASTER_TX_BUF_DISABLE 0
#define I2C_MASTER_RX_BUF_DISABLE 0

// MPU6050 I2C address
#define MPU6050_ADDR 0x68
#define MPU6050_WHO_AM_I_REG 0x75
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_TEMP 0x41

// I2C setup for LCD
#define I2C_LCD_NUM I2C_NUM_1
#define I2C_LCD_SDA_IO 38
#define I2C_LCD_SCL_IO 37
#define I2C_LCD_FREQ_HZ 100000

// LCD I2C addresses
#define LCD_ADDR 0x27
#define LCD_BACKLIGHT 0x08
#define LCD_ENABLE 0x04
#define LCD_RW 0x02
#define LCD_RS 0x01

// Function declarations
esp_err_t i2c_master_init();
esp_err_t i2c_LCD_init();
esp_err_t i2c_send_data_block(uint8_t reg_addr, uint8_t data);
esp_err_t i2c_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len);
esp_err_t lcd_i2c_write(uint8_t data);
void lcd_pulse(uint8_t data);
void lcd_send_nibble(uint8_t nibble, uint8_t rs);
void lcd_send_byte(uint8_t value, uint8_t rs);
void lcd_cmd(uint8_t cmd);
void lcd_data(uint8_t data);
void lcd_clear(void);
void lcd_set_cursor(uint8_t col, uint8_t row);
void lcd_print(const char *fmt, ...);
void lcd_init(void);
void setup_gpio();
char readKeyPadblock(char _keys[4][4], int _scanColPins[4], int _rowPins[4]);
float readTemperature(adc1_channel_t channel, float nominalRes, float B);
void app_main();

#endif // HEADER_H