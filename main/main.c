#include "header.h"

// Global variable definitions
int scanRowPins[ROWS] = {36, 35, 0, 45};
int colPins[COLS] = {48, 47, 21, 20};
char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}};

static const char *TAG = "MPU6050";
static const char *LCD = "LCD_I2C";
bool unlocked = false;

/*
 * Function: app_main
 * -------------------
 * Main application logic for keypad-based access control.
 */

void app_main()
{
    setup_gpio();

    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(TAG, "I2C initialized");

    ESP_ERROR_CHECK(i2c_LCD_init());
    ESP_LOGI(LCD, "LCD I2C initialized");

    lcd_init();

    // Wake up MPU6050 (clear sleep bit)
    ESP_ERROR_CHECK(i2c_send_data_block(MPU6050_PWR_MGMT_1, 0x00)); // Initialize GPIOs

    const char *correct_code = "1234"; // Correct access code
    while (1)
    {
        unlocked = false;           // Reset unlocked state
        char entered_code[5] = {0}; // Buffer for entered code
        int index = 0;              // Index for entered code
        
        lcd_set_cursor(0, 0);
        lcd_print("System running");
        vTaskDelay(pdMS_TO_TICKS(1000));
        lcd_clear();
        lcd_set_cursor(0, 0);
        lcd_print("Enter 4-digit");
        lcd_set_cursor(0, 1);
        lcd_print("code: ");
        vTaskDelay(pdMS_TO_TICKS(3000));
        lcd_clear();

        uint32_t start_time = esp_timer_get_time() / 1000;        // Get current time in ms
        while ((esp_timer_get_time() / 1000 - start_time) < 3000) // 3-second timeout
        {
            lcd_set_cursor(0, 0);
            lcd_print("System running");

            // Non-blocking keypad check
            char key = readKeyPadblock(keys, colPins, scanRowPins);
            if (key != '\0') // If a key is pressed, exit loop
                break;

            vTaskDelay(pdMS_TO_TICKS(100)); // Small delay to avoid flooding
        }

        while (unlocked == false) // Loop until unlocked
        {
            char key = readKeyPadblock(keys, colPins, scanRowPins); // Read keypad input
            if (key >= '0' && key <= '9')                           // Check if input is a digit
            {
                entered_code[index++] = key;      // Store the digit
                lcd_set_cursor(6 + index - 1, 1); // Position cursor after "code: "
                lcd_print("*");                   // Print asterisk for feedback

                if (index == 4) // If 4 digits are entered
                {
                    entered_code[4] = '\0'; // Null-terminate the string

                    if (strcmp(entered_code, correct_code) == 0) // Check if code is correct
                    {
                        lcd_clear();
                        // Read and display MPU6050 data
                        uint8_t data[14];
                        ESP_ERROR_CHECK(i2c_read_bytes(MPU6050_ACCEL_XOUT_H, data, sizeof(data))); // Read sensor data

                        int16_t ax = (data[0] << 8) | data[1];
                        int16_t ay = (data[2] << 8) | data[3]; 
                        int16_t az = (data[4] << 8) | data[5];

                        int16_t temp = (data[6] << 8) | data[7];
                        float temperature = (temp / 340.0) + 36.53;

                        int16_t gx = (data[8] << 8) | data[9];
                        int16_t gy = (data[10] << 8) | data[11];
                        int16_t gz = (data[12] << 8) | data[13];
                        
                        gpio_set_level(Green_LED, 1); // Turn on green LED
                        lcd_set_cursor(0, 0);
                        lcd_print("Access granted!");
                        vTaskDelay(pdMS_TO_TICKS(5000));
                        lcd_clear();
                        gpio_set_level(Green_LED, 0); // Turn off green LED

                        for (int i = 0; i < 2; i++){  // delay to avoid I2C conflict
                        lcd_print("Accel: X=%d", ax);
                        lcd_set_cursor(0, 1);
                        lcd_print("Y=%d Z=%d", ay, az);
                        vTaskDelay(pdMS_TO_TICKS(3000));
                        lcd_clear();

                        lcd_set_cursor(0, 0);
                        lcd_print("Gyro: X=%d", gx);
                        lcd_set_cursor(0, 1);
                        lcd_print("Y=%d Z=%d", gy, gz);
                        vTaskDelay(pdMS_TO_TICKS(3000));
                        lcd_clear();

                        lcd_set_cursor(0, 0);
                        lcd_print("Temperature:");
                        lcd_set_cursor(0, 1);
                        lcd_print("%.2f C", temperature);
                        vTaskDelay(pdMS_TO_TICKS(3000));
                        lcd_clear();
                        }
                    }
                    else // If code is incorrect
                    {
                        gpio_set_level(Red_LED, 1); // Turn on red LED
                        lcd_clear();
                        lcd_print("Access denied");
                        vTaskDelay(pdMS_TO_TICKS(2000)); // Wait 2 seconds
                        gpio_set_level(Red_LED, 0);      // Turn off red LED
                    }
                    lcd_clear();
                    index = 0;                                     // Reset index
                    memset(entered_code, 0, sizeof(entered_code)); // Clear entered code
                    break;
                }
            }
        }
    }
}