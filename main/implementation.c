#include "header.h"

/*
 * Function: i2c_master_init
 * -------------------
 * Initializes the I2C master interface.
 */
esp_err_t i2c_master_init()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK)
        return err;

    return i2c_driver_install(I2C_MASTER_NUM,
                              conf.mode,
                              I2C_MASTER_RX_BUF_DISABLE,
                              I2C_MASTER_TX_BUF_DISABLE,
                              0);
}

/*
 * Function: i2c_LCD_init
 * -------------------
 * Initializes the I2C interface for the LCD.
 */
esp_err_t i2c_LCD_init()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_LCD_SDA_IO,
        .scl_io_num = I2C_LCD_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_LCD_FREQ_HZ};

    esp_err_t err = i2c_param_config(I2C_LCD_NUM, &conf);
    if (err != ESP_OK)
        return err;

    return i2c_driver_install(I2C_LCD_NUM, conf.mode, 0, 0, 0);
}

/*
 * Function: i2c_send_data_block
 * -------------------
 * Sends a block of data to a specified register over I2C.
 */
esp_err_t i2c_send_data_block(uint8_t reg_addr, uint8_t data)
{
    // This function just passes the arguments directly.
    // last arg is timeout in ticks.
    uint8_t buf[2] = {reg_addr, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM,
                                      MPU6050_ADDR,
                                      buf,
                                      sizeof(buf),
                                      1000 / portTICK_PERIOD_MS);
}
/*
 * Function: i2c_read_bytes
 * -------------------
 * Reads a block of data from a specified register over I2C.
 */
esp_err_t i2c_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM,
                                        MPU6050_ADDR,
                                        &reg_addr,
                                        1,
                                        data,
                                        len,
                                        1000 / portTICK_PERIOD_MS);
}

/*
 * Function: lcd_i2c_write
 * -------------------
 * Writes a byte of data to the LCD over I2C.
 */
esp_err_t lcd_i2c_write(uint8_t dataLCD)
{
    return i2c_master_write_to_device(
        I2C_LCD_NUM,
        LCD_ADDR,
        &dataLCD,
        1,
        pdMS_TO_TICKS(100));
}

/*
 * Function: lcd_pulse
 * -------------------
 * Generates a pulse on the LCD enable line.
 */
void lcd_pulse(uint8_t data)
{
    lcd_i2c_write(data | LCD_ENABLE);
    vTaskDelay(1);
    lcd_i2c_write(data & ~LCD_ENABLE);
    vTaskDelay(1);
}

/*
 * Function: lcd_send_nibble
 * -------------------
 * Sends 4 bits (nibble) to the LCD.
 */
void lcd_send_nibble(uint8_t nibble, uint8_t rs)
{
    uint8_t data = (nibble << 4) | LCD_BACKLIGHT;
    if (rs)
        data |= LCD_RS;

    lcd_i2c_write(data);
    lcd_pulse(data);
}

/*
 * Function: lcd_send_byte
 * -------------------
 * Sends a full byte to the LCD.
 */
void lcd_send_byte(uint8_t value, uint8_t rs)
{
    lcd_send_nibble(value >> 4, rs);
    vTaskDelay(pdMS_TO_TICKS(0));  // minimal delay
    lcd_send_nibble(value & 0x0F, rs);
    vTaskDelay(pdMS_TO_TICKS(1));
}

/* -------------------------------------------------- */
/* LCD helpers                                         */
/* -------------------------------------------------- */
/*
 * Function: lcd_cmd
 * -------------------
 * Sends a command byte to the LCD.
 */
void lcd_cmd(uint8_t cmd)
{
    lcd_send_byte(cmd, 0);
}

/*
 * Function: lcd_data
 * -------------------
 * Sends a data byte to the LCD.
 */
void lcd_data(uint8_t data)
{
    lcd_send_byte(data, 1);
}

/* -------------------------------------------------- */
/* LCD API                                             */
/* -------------------------------------------------- */
/*
 * Function: lcd_clear
 * -------------------
 * Clears the LCD display.
 */
void lcd_clear(void)
{
    lcd_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(2));
}

/*
 * Function: lcd_set_cursor
 * -------------------
 * Sets the cursor position on the LCD.
 */
void lcd_set_cursor(uint8_t col, uint8_t row)
{
    uint8_t row_offsets[] = {0x00, 0x40};
    lcd_cmd(0x80 | (col + row_offsets[row]));
}

/*
 * Function: lcd_print
 * -------------------
 * Prints a string to the LCD.
 */
void lcd_print(const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    for (char *p = buf; *p; ++p)
        lcd_data((uint8_t)*p);
}
/*
 * Function: lcd_init
 * -------------------
 * Initializes the LCD.
 */
void lcd_init(void)
{
    vTaskDelay(pdMS_TO_TICKS(50));

    lcd_send_nibble(0x03, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
    lcd_send_nibble(0x03, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
    lcd_send_nibble(0x03, 0);
    vTaskDelay(pdMS_TO_TICKS(1));
    lcd_send_nibble(0x02, 0); // 4-bit mode

    lcd_cmd(0x28); // 4-bit, 2-line
    lcd_cmd(0x0C); // display ON, cursor OFF
    lcd_cmd(0x06); // entry mode
    lcd_clear();
}

/*
 * Function: setup_gpio
 * -------------------
 * Configures GPIO pins for the keypad, LEDs, and ADC.
 */
void setup_gpio()
{
    // ADC setup for temperature sensor
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_3, ADC_ATTEN_DB_11);

    // Configure keypad row pins as outputs and set them high
    for (int i = 0; i < ROWS; i++)
    {
        gpio_set_direction(scanRowPins[i], GPIO_MODE_OUTPUT);
        gpio_set_level(scanRowPins[i], 1);
    }

    // Configure keypad column pins as inputs with pull-up resistors
    for (int i = 0; i < COLS; i++)
    {
        gpio_set_direction(colPins[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(colPins[i], GPIO_PULLUP_ONLY);
    }

    // Configure LED pins as outputs and turn them off initially
    gpio_set_direction(Green_LED, GPIO_MODE_OUTPUT);
    gpio_set_direction(Red_LED, GPIO_MODE_OUTPUT);
}

/*
 * Function: readKeyPadblock
 * -------------------
 * Reads the keypad and returns the pressed key in a blocking manner.
 */
char readKeyPadblock(char _keys[4][4], int _scanColPins[4], int _rowPins[4])
{
    char retVal = '\0'; // Variable to store the pressed key
    do
    {
        for (int i = 0; i < ROWS; i++)
        {
            // Set all rows high, then set the current row low
            for (int r = 0; r < ROWS; r++)
                gpio_set_level(_rowPins[r], 1);
            gpio_set_level(_rowPins[i], 0);
            vTaskDelay(pdMS_TO_TICKS(5)); // Small delay for stabilization

            // Check each column for a pressed key
            for (int j = 0; j < COLS; j++)
            {
                if (gpio_get_level(_scanColPins[j]) == 0)
                {
                    retVal = _keys[i][j];          // Store the pressed key
                    vTaskDelay(pdMS_TO_TICKS(50)); // Debounce delay
                    while (gpio_get_level(_scanColPins[j]) == 0)
                        vTaskDelay(pdMS_TO_TICKS(50)); // Wait for key release
                    for (int r = 0; r < ROWS; r++)
                        gpio_set_level(_rowPins[r], 1); // Reset rows
                    return retVal;                      // Return the pressed key
                }
            }
        }
    } while (retVal == '\0'); // Repeat until a key is pressed
    return retVal;
}

/*
 * Function: readTemperature
 * -------------------
 * Reads the temperature from a thermistor and converts it to Celsius.
 */
float readTemperature(adc1_channel_t channel, float nominalRes, float B)
{
    float RT = 0.00f;                                  // Thermistor resistance
    float T1 = 298.15f;                                // 25°C in Kelvin
    float T2 = 0.00f;                                  // Temperature in Kelvin
    float raw_value = adc1_get_raw(channel);           // ADC raw value
    float VRT = (raw_value * 3.3f) / 4095.0f;          // Voltage across thermistor
    RT = nominalRes * VRT / (3.3f - VRT);              // Calculate resistance
    T2 = 1 / ((1 / T1) + (logf(RT / nominalRes) / B)); // Calculate temperature in Kelvin
    return T2 - 273.15f;                               // Convert to Celsius
}