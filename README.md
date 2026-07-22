# BME280 / BMP280 Embedded C Driver

A lightweight, portable, and highly efficient C library for interfacing with Bosch BME280 (Temperature, Pressure, Humidity) and BMP280 (Temperature, Pressure) environmental sensors. 

Designed specifically for embedded systems, this driver ensures an extremely low memory footprint and straightforward integration, whether you are running bare-metal on an 8-bit AVR microcontroller or utilizing an RTOS like RIOT.

## ⚙️ Features

* **Universal Sensor Support:** Compatible with both BME280 and BMP280 modules.
* **Hardware Agnostic:** Easily portable to any platform by implementing simple I2C or SPI read/write interface functions.
* **Memory Safe:** Zero dynamic memory allocation (`malloc`/`free`), making it perfectly safe for resource-constrained environments.
* **Precision:** Includes full implementation of the factory-calibrated compensation algorithms for accurate environmental readings.

## 📁 Repository Structure

* `BME280_Driver.h`: Header file containing register definitions, configuration structures, and the public API.
* `BME280_Driver.c`: Core implementation of the sensor communication and data compensation logic.

## 🚀 Getting Started

### 1. Include the Library
Simply drop `BME280_Driver.c` and `BME280_Driver.h` into your project's source tree and include the header:

```c
#include "BME280_Driver.h"
```

### 2. Porting the Interface
To use the library, you need to link it to your microcontroller's hardware I2C or SPI functions. Example for I2C:

```c
// Example wrapper for your specific MCU's I2C write function
int8_t user_i2c_write(uint8_t dev_id, uint8_t reg_addr, uint8_t *reg_data, uint16_t len) {
    // Implement hardware-specific I2C write here
    return 0; // Return 0 on success
}

// Example wrapper for your specific MCU's I2C read function
int8_t user_i2c_read(uint8_t dev_id, uint8_t reg_addr, uint8_t *reg_data, uint16_t len) {
    // Implement hardware-specific I2C read here
    return 0; // Return 0 on success
}
```

### 3. Initialization and Reading Data
```c
int main(void) {
    // 1. Initialize your hardware interfaces (I2C/SPI)
    // hardware_i2c_init();

    // 2. Setup the sensor structure
    struct bme280_dev dev;
    dev.dev_id = BME280_I2C_ADDR_PRIM; // Primary I2C address
    dev.intf = BME280_I2C_INTF;
    dev.read = user_i2c_read;
    dev.write = user_i2c_write;
    // dev.delay_ms = user_delay_ms; // Provide a delay function if required

    // 3. Initialize the sensor
    int8_t rslt = bme280_init(&dev);
    if (rslt != BME280_OK) {
        // Handle initialization error
    }

    // 4. Configure sensor settings (Oversampling, Standby time, Filter)
    // ... setup configuration ...
    
    // 5. Read data in a loop
    struct bme280_data comp_data;
    while (1) {
        // Trigger measurement or read if in normal mode
        rslt = bme280_get_sensor_data(BME280_ALL, &comp_data, &dev);
        
        if (rslt == BME280_OK) {
            // Data is successfully read and compensated!
            // Temperature: comp_data.temperature
            // Pressure: comp_data.pressure
            // Humidity: comp_data.humidity
        }
        
        // delay between reads
    }
    
    return 0;
}
```
