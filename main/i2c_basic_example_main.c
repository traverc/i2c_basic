//Example to read from Microchip TC74 Serial Digital Thermal Sensor
#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#define I2C_CONTROLLER_SCL_IO           6           // GPIO number used for I2C controller clock 
#define I2C_CONTROLLER_SDA_IO           7           // GPIO number used for I2C controller data  
#define I2C_CONTROLLER_NUM              I2C_NUM_0   // I2C port number for controller dev 
#define I2C_CONTROLLER_FREQ_HZ          100000      // I2C controller clock frequency for Temp sensor is 100KHz
#define I2C_CONTROLLER_TIMEOUT_MS       100         // Number of ms to wait for transaction to complete
#define TC74_SENSOR_ADDR                0x4D        // Address of the TC74 sensor is 1001 101b = 77 = 0x4D
#define TEMP_REG                    0x00        // Temperature register  
#define CONFIG_REG                  0x01

// Function to read from temperature sensor
uint8_t read_temp_poll(i2c_master_dev_handle_t TC74A_handle) {
    uint8_t t_reg = TEMP_REG;
    uint8_t c_reg = CONFIG_REG;
    uint8_t temp_data = 0;
    uint8_t conf_data = 0;
    // Read CONFIG register and check for status bit
    i2c_master_transmit_receive(TC74A_handle, &c_reg, 1, &conf_data, 1, -1);
    if ((0x40 & conf_data)==0x40) {
    // Performs write followed by read if data is ready
    i2c_master_transmit_receive(TC74A_handle, &t_reg, 1, &temp_data, 1, -1);  
    return temp_data;
    } else {
        return 0xFF;  //otherwise return all ones as a "error"
    }
}

void app_main(void)
{   
    uint8_t temperature = 0;

    i2c_master_bus_config_t bus_config = {  //Allocate controller bus instance
        .i2c_port = I2C_CONTROLLER_NUM,
        .sda_io_num = I2C_CONTROLLER_SDA_IO,
        .scl_io_num = I2C_CONTROLLER_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));  

    i2c_device_config_t dev_config = {  //Allocate device instance
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TC74_SENSOR_ADDR,
        .scl_speed_hz = I2C_CONTROLLER_FREQ_HZ,
    };
    i2c_master_dev_handle_t TC74A_handle;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_config, &TC74A_handle));

    while(1) {
        temperature = read_temp_poll(TC74A_handle);
        printf("Temp data: %d \n", temperature);
        vTaskDelay(10);
    }

}
