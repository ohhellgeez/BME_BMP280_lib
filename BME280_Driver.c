/*
 * BME280_Driver.c
 *
 *  Created on: 3 февр. 2026 г.
 *      Author: ilyarazinkin
 */
#include "BME280_Driver.h"

//Раскоментировать эту строку если ваш датчик это BME280
//#define BME280 


//Управление пином CS
static void cs_low(bme280_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_RESET);
}
static void cs_high(bme280_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_SET);
}

//Чтение регистра
static uint8_t read_reg(bme280_t *dev, uint8_t reg)
{
    uint8_t tx = reg | 0x80;
    uint8_t rx = 0;

    cs_low(dev);
    //HAL_Delay(100);
    //HAL_SPI_TransmitReceive(dev->spi, &tx, &rx, 1, 100);

    HAL_SPI_Transmit(dev->spi, &tx, 1, 100);
    HAL_SPI_Receive(dev->spi, &rx, 1, 100);
    cs_high(dev);

    return rx;
}

//Запись регистра
static void write_reg(bme280_t *dev, uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = {reg & 0x7F, value};

    cs_low(dev);
    HAL_SPI_Transmit(dev->spi, tx, 2, 100);
    cs_high(dev);
}

//Чтение пакета данных 
static bool brust_read(bme280_t *dev, uint8_t reg, uint8_t *data, uint8_t len)
{
    uint8_t tx = reg | 0x80;

    cs_low(dev);
    if(HAL_SPI_Transmit(dev->spi, &tx, 1, 100) != HAL_OK)
    {
        cs_high(dev);
        return false;
    }
    if(HAL_SPI_Receive(dev->spi, data, len, 100) != HAL_OK)
    {
        cs_high(dev);
        return false;
    }
    cs_high(dev);
    return true;
}

//Компинсация температуры
static int32_t compensate_temp(bme280_t *dev, int32_t adc_T)
{
    int32_t var1, var2;
    
    var1 = ((((adc_T >> 3) - ((int32_t)dev->calib.dig_T1 << 1))) * 
            ((int32_t)dev->calib.dig_T2)) >> 11;
    
    var2 = (((((adc_T >> 4) - ((int32_t)dev->calib.dig_T1)) * 
             ((adc_T >> 4) - ((int32_t)dev->calib.dig_T1))) >> 12) * 
            ((int32_t)dev->calib.dig_T3)) >> 14;
    
    dev->t_fine = var1 + var2;
    
    return (dev->t_fine * 5 + 128) >> 8;
}

//Компенсация давления 
static uint32_t compensate_press(bme280_t *dev, int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = ((int64_t)dev->t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dev->calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)dev->calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)dev->calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)dev->calib.dig_P3) >> 8) + ((var1 * (int64_t)dev->calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1) * ((int64_t)dev->calib.dig_P1)) >> 33;
    if(var1 == 0)
        return 0;
    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125)/var1;
    var1 = (((int64_t)dev->calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dev->calib.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dev->calib.dig_P7) << 4);
    return (uint32_t)p;
}

//Установка режима измерения как команда для начала измерения в FORCED_MODE
static void start_measurment_forced(bme280_t *dev)
{
    uint8_t start_command = read_reg(dev, 0xF4);
    start_command = start_command | 0x01;
    write_reg(dev, 0xF4, start_command);
}

//Компенсация влажности
#ifdef BME280
static uint32_t compensate_hum(bme280_t *dev, int32_t adc_H) {
    int32_t v_x1_u32r;

    v_x1_u32r = (dev->t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)dev->calib.dig_H4) << 20) - (((int32_t)dev->calib.dig_H5) * v_x1_u32r)) + ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)dev->calib.dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)dev->calib.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * ((int32_t)dev->calib.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)dev->calib.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0) ? 0 : v_x1_u32r;
    v_x1_u32r = (v_x1_u32r > 419430400) ? 419430400 : v_x1_u32r;

    return (uint32_t)(v_x1_u32r >> 12);
}
#endif
//Инициализация
bool bme280_init(bme280_t *dev, SPI_HandleTypeDef *spi, GPIO_TypeDef *cs_port, uint16_t cs_pin)
{
    dev->spi = spi;
    dev->cs_port = cs_port;
    dev->cs_pin = cs_pin;

    if(read_reg(dev, 0xD0) != 0x58)
    {
        return false;
    }
    //Сброс
    write_reg(dev, 0xE0, 0xB6);
    HAL_Delay(10);

    // Ждем завершения копирования калибровки
    while (read_reg(dev, 0xF3) & 0x01);

    //читаем калибровочные данные
    uint8_t buffer[33];
    brust_read(dev, 0x88, buffer, 26);
    brust_read(dev, 0xE1, buffer + 26, 7);

    // Распаковываем калибровку
    dev->calib.dig_T1 = (buffer[1] << 8) | buffer[0];
    dev->calib.dig_T2 = (buffer[3] << 8) | buffer[2];
    dev->calib.dig_T3 = (buffer[5] << 8) | buffer[4];
    
    dev->calib.dig_P1 = (buffer[7] << 8) | buffer[6];
    dev->calib.dig_P2 = (buffer[9] << 8) | buffer[8];
    dev->calib.dig_P3 = (buffer[11] << 8) | buffer[10];
    dev->calib.dig_P4 = (buffer[13] << 8) | buffer[12];
    dev->calib.dig_P5 = (buffer[15] << 8) | buffer[14];
    dev->calib.dig_P6 = (buffer[17] << 8) | buffer[16];
    dev->calib.dig_P7 = (buffer[19] << 8) | buffer[18];
    dev->calib.dig_P8 = (buffer[21] << 8) | buffer[20];
    dev->calib.dig_P9 = (buffer[23] << 8) | buffer[22];
    
    #ifdef BME280
    dev->calib.dig_H1 = buffer[25];
    dev->calib.dig_H2 = (buffer[27] << 8) | buffer[26];
    dev->calib.dig_H3 = buffer[28];
//    dev->calib.dig_H4 = (int16_t)((buffer[29] << 4) | (buffer[30] & 0x0F));
//    dev->calib.dig_H5 = (int16_t)((buffer[31] << 4) | (buffer[30] >> 4));
    // dig_H4: [7:0] = 0xE4, [11:8] = 0xE5[3:0]
    dev->calib.dig_H4 = (int16_t)((buffer[29] << 4) | (buffer[30] & 0x0F));

    // dig_H5: [7:4] = 0xE5[7:4], [3:0] = 0xE6
    dev->calib.dig_H5 = (int16_t)((buffer[30] >> 4) | (buffer[31] << 4));
    dev->calib.dig_H6 = (int8_t)buffer[32];
    #endif

    //настройка по умолчанию
    dev->mode = BME280_FORCE_MODE;
    dev->temp_os = BME280_OS_1X;
    dev->press_os = BME280_OS_1X;
    #ifdef BME280
    dev->hum_os = BME280_OS_1X;
    write_reg(dev, 0xF2, dev->hum_os);  // влажность
    #endif
    write_reg(dev, 0xF4, (dev->temp_os << 5) | (dev->press_os << 2) | dev->mode);
    write_reg(dev, 0xF5, 0x00);  // фильтр выключен
    dev->initialized = true;
    return true;
}

#ifdef BME280
void bme280_set_config(bme280_t *dev, bme280_mode_t mode,
                       bme280_os_t temp_os, bme280_os_t press_os, bme280_os_t hum_os) {
    dev->mode = mode;
    dev->temp_os = temp_os;
    dev->press_os = press_os;
    dev->hum_os = hum_os;
    
    write_reg(dev, 0xF2, hum_os);
    write_reg(dev, 0xF4, (temp_os << 5) | (press_os << 2) | mode);
}
#else
    void bmp280_set_config(bme280_t *dev, bme280_mode_t mode,
                       bme280_os_t temp_os, bme280_os_t press_os) {
    dev->mode = mode;
    dev->temp_os = temp_os;
    dev->press_os = press_os;
    write_reg(dev, 0xF4, (temp_os << 5) | (press_os << 2) | mode);
    }
#endif


// 3. ЧТЕНИЕ ВСЕХ ДАННЫХ
bool bme280_read(bme280_t *dev) {
    if (!dev->initialized) return false;

    if(dev->mode == BME280_FORCE_MODE)
    {
        if((read_reg(dev, 0xF3) & 8) != 0)
            return false;
        else
        {
            start_measurment_forced(dev);
            HAL_Delay(10);
        }
    }

    uint8_t data[8];
    
    // Burst read всех данных
    if (!brust_read(dev, 0xF7, data, 8)) {
        return false;
    }
    
    // Распаковываем сырые данные
    int32_t adc_p = (data[0] << 12) | (data[1] << 4) | (data[2] >> 4);
    int32_t adc_t = (data[3] << 12) | (data[4] << 4) | (data[5] >> 4);
#ifdef BME280
    int32_t adc_h = (data[6] << 8) | data[7];
#endif
    // Компенсируем
    int32_t temp_scaled = compensate_temp(dev, adc_t);
    uint32_t press_pa = compensate_press(dev, adc_p);

    #ifdef BME280
    uint32_t hum_scaled = compensate_hum(dev, adc_h);
    #endif
    // Конвертируем в нормальные единицы
    dev->temperature = temp_scaled / 100.0f;  // было ×100
    dev->pressure = press_pa / 256.0f / 1000.0;       // Па → кПа
#ifdef BME280
    dev->humidity = hum_scaled / 1024.0f;    // было Q22.10
#endif
    return true;
}


// 4-6. БЫСТРЫЕ ФУНКЦИИ (просто обертки)
float bme280_read_temperature(bme280_t *dev) {
   // if (bme280_read(dev)) {
   bme280_read(dev);
        return dev->temperature;
    //}
   // return -999.0f;  // код ошибки
}

float bme280_read_pressure(bme280_t *dev) {
   // if (bme280_read(dev)) {
   bme280_read(dev);
        return dev->pressure;
  // }
  // return -999.0f;
}

#ifdef BME280
float bme280_read_humidity(bme280_t *dev) {
   // if (bme280_read(dev)) {
   bme280_read(dev);
        return dev->humidity;
  //  }
   // return -999.0f;
}
#endif
//остановился тут
