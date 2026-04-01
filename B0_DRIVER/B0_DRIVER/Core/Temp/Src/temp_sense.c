#include "temp_sense.h"


/*
Function that
*/
uint8_t TempSense_SetSettings(temp_sense_settings_t set, I2C_HandleTypeDef* hi2c, uint16_t address) {
    uint8_t config_register = 0;
    //copy settings to register
    config_register = config_register | (set.one_shot << 7);
    config_register = config_register | (set.conversion_rate << 5);
    config_register = config_register | (set.fault_measurement_trigger_count << 3);
    config_register = config_register | (set.alert_polarity << 2);
    config_register = config_register | (set.alert_mode << 1);
    config_register = config_register | (set.shutdown_mode << 0);

    //Send settings register through to the given address
    HAL_StatusTypeDef send_status = HAL_I2C_Mem_Write(hi2c, address, TEMP_SENSE_CONFIG,
        I2C_MEMADD_SIZE_8BIT, config_register, sizeof(config_register), 100);
    if (send_status != HAL_OK) {
        return -1; // Error: Sensor not found
    }

    //Send Low Limit Register
    uint16_t temp_register = ((int16_t) (set.low_limit/TEMP_SENSE_LSB)) << 4;
    send_status = HAL_I2C_Mem_Write(hi2c, address, TEMP_LOW_LIMIT, I2C_MEMADD_SIZE_16BIT, &temp_register, sizeof(temp_register), 100);
    //Send High Limit Register
    temp_register = ((int16_t) (set.high_limit/TEMP_SENSE_LSB)) << 4;
    send_status = HAL_I2C_Mem_Write(hi2c, address, TEMP_HIGH_LIMIT, I2C_MEMADD_SIZE_16BIT, &temp_register, sizeof(temp_register), 100);
    return 0;
}

uint8_t TempSense_Init(I2C_HandleTypeDef *hi2c, temp_sense_settings_t* settings_ptr) {
    if (hi2c == NULL) {
        return -1; // Error: Invalid I2C handler
    }

    temp_sense_settings_t settings;

    if (settings_ptr == NULL) {
        settings = default_temp_sense_settings;
    } else {
        settings = *settings_ptr;
    }
    // Hold this pointer to the i2c handler - assumes handler should have been activated already to obtain this
    tempSenseHandler = hi2c;

    // Loop through all the individual sensors, wake them if they are there

    for (int i = 0; i < NUM_TEMP_SENSOR; i++) {
        uint16_t i2c_addr = temp_sense_addresses[i];
        //See if the addr is NULL - no sensor there
        if (i2c_addr == 0x00) {
            continue;
        }
        // sensor at address - begin setup
        TempSense_SetSettings(settings, hi2c, i2c_addr);

        // Test sensor connectivity by getting the device_id
        uint16_t device_id = 0;
        // HAL_StatusTypeDef recieve_status = HAL_I2C_Mem_Read(hi2c, i2c_addr,
        //     TEMP_SENSE_DEVICE_ID, I2C_MEMADD_SIZE_8BIT, &device_id, 1, 100);
        // if ((recieve_status != HAL_OK) & (device_id != 0)) {
        //     return -1; // Error: Sensor not found
        // }

    }

    return 0;
}




uint8_t TempSense_ReadSensor(I2C_HandleTypeDef *hi2c, uint16_t address, float *temp) {
    uint8_t raw_temp[2] = {0,0};
    //Read the Raw temperature
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(hi2c, address, TEMP_SENSE_DATA, I2C_MEMADD_SIZE_16BIT,
        &raw_temp, sizeof(raw_temp), 100);
    status = HAL_I2C_IsDeviceReady(hi2c, address, 1, 100);
    //read the temp and put in pointed temp
    int16_t reconstructed = raw_temp[0] << 8 | raw_temp[1];
    *temp = ((float) (reconstructed >> 4) * TEMP_SENSE_LSB);

    if (status != HAL_OK) {
        return -1;
    }

    return 0;
}

//
// uint8_t TempSense_ReadAllSensors(I2C_HandleTypeDef *hi2c, float *temps) {
//
// }