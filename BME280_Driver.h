#ifndef BME280_DRIVER_H
#define BME280_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include <main.h>


//If you have BME280(trmperature, pressure and humidity sensor) uncomment this define
//If you habe BMP280 (trmperature and pressure sensor) comment this define

//#define BME280

//Режимы работы датчика
typedef enum 
{
    BME280_SLEEP_MODE = 0x00,
    BME280_FORCE_MODE = 0x01, // 01 либо 10
    BME280_NORMAL_MODE = 0x03
} bme280_mode_t;

//Oversampling - сколько измерений усредняется
typedef enum
{
    BME280_OS_SKIPPED = 0x00,
    BME280_OS_1X = 0x01,
    BME280_OS_2X = 0x02,
    BME280_OS_4X = 0x03,
    BME280_OS_8X = 0x04,
    BME280_OS_16X = 0x05
} bme280_os_t;

//Калибровочные значения
typedef struct
{
    uint16_t dig_T1;
    int16_t dig_T2, dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4, dig_H5;
    int8_t dig_H6;
} bme280_calib_t;

//Структура датчика
typedef struct
{
    bme280_mode_t mode;
    bme280_os_t temp_os;
    bme280_os_t press_os;
    bme280_os_t hum_os;
    bme280_calib_t calib;
    float temperature;
    float pressure;
    float humidity;
    bool initialized;
    SPI_HandleTypeDef *spi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    int32_t t_fine;
} bme280_t;

//Функция инициализации
bool bme280_init(bme280_t *dev, SPI_HandleTypeDef *spi, GPIO_TypeDef *cs_port, uint16_t cs_pin);

//Настройка режима
void bme280_set_config(bme280_t *dev, bme280_mode_t mode, bme280_os_t temp_os, bme280_os_t press_os, bme280_os_t hum_os);

//Чтение всех данных (температуа, давление, влажность)
bool bme280_read(bme280_t *dev);

//Чтение температуры
float bme280_read_temperature(bme280_t *dev);

//Чтение давления
float bme280_read_pressure(bme280_t *dev);

#ifdef BME280
//Чтение влажности
float bme280_read_humidity(bme280_t *dev);
#endif

//Измерение в FORCED_MODE
bool bme280_read_forced(bme280_t *dev);

#endif // BME280_DRIVER_H
