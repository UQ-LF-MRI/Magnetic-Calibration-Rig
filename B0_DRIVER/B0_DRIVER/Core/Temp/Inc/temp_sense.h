#ifndef TEMP_SENSE_H
#define TEMP_SENSE_H

#include <math.h>

#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_i2c.h"

#include <stdint.h>

// Define addresses for I2C Temperature sensors
#define TEMP_SENSE_I2C_ADDRESS_ONE (0x49 << 1)
#define TEMP_SENSE_I2C_ADDRESS_TWO 0x4C
#define TEMP_SENSE_I2C_ADDRESS_THREE 0X00

//NULL POINTER
#define NUM_TEMP_SENSOR 2

//Define Registers for the temperature sensors
#define TEMP_SENSE_DATA 0x00
#define TEMP_SENSE_CONFIG 0x01
#define TEMP_HIGH_LIMIT 0x02
#define TEMP_LOW_LIMIT 0x03
#define TEMP_SENSE_DEVICE_ID 0x0F

//Define the LSB for temp sensor
#define TEMP_SENSE_LSB 0.0625f // LSB for temperature in Celsius (0.0625°C per LSB)

//Define enums for  purpose of settings
typedef enum TMP1075_ONE_SHOT_MODE {
    OS_MODE_ONESHOT = 1,
    OS_MODE_CONTINUOUS = 0
} TMP1075_ONE_SHOT_MODE;
typedef enum TMP1075_CONVERSION_RATE {
    CONVERSION_RATE_27D5 = 0x0,
    CONVERSION_RATE_55 = 0x1,
    CONVERSION_RATE_110 = 0x2,
    CONVERSION_RATE_220 = 0x3
} TMP1075_CONVERSION_RATE;
typedef enum TMP1075_FAULT_MEASUREMENT_TRIGGER_COUNT {
    FAULT_MEAS_TRIGGER_COUNT_ONE = 0x0,
    FAULT_MEAS_TRIGGER_COUNT_TWO = 0x1,
    FAULT_MEAS_TRIGGER_COUNT_THREE = 0x2,
    FAULT_MEAS_TRIGGER_COUNT_FOUR = 0x3
} TMP1075_FAULT_MEASUREMENT_TRIGGER_COUNT;
typedef enum TMP1075_ALERT_POLARITY {
    ALERT_ACTIVE_LOW = 0,
    T_ACTIVE_HIGH = 1
} TMP1075_ALERT_POLARITY;
typedef enum TMP1075_ALERT_MODE {
    ALERT_MODE_INTERRUPT = 1,
    ALERT_MODE_COMPARATOR = 0
} TMP1075_ALERT_MODE;
typedef enum TMP1075_SHUTDOWN_MODE {
    SHUTDOWN_MODE_NORMAL = 0,
    SHUTDOWN_MODE_SHUTDOWN = 1
} TMP1075_SHUTDOWN_MODE;
// Define the stored values
static I2C_HandleTypeDef* tempSenseHandler;
static const uint8_t temp_sense_addresses[3] = {
    TEMP_SENSE_I2C_ADDRESS_ONE,
    TEMP_SENSE_I2C_ADDRESS_TWO,
    TEMP_SENSE_I2C_ADDRESS_THREE
};


static uint16_t temp_sense_config_registers[3] = {0,0,0};


//Define a struct for the temperature sensor return values
typedef struct {
    float temperatures[3]; // Array to hold temperatures from 3 sensors
    uint8_t ok; // Status flag to indicate if all sensors are within range
} temp_sense_data;

typedef struct {
    //config register
    TMP1075_ONE_SHOT_MODE one_shot; // Flag to indicate if one-shot mode is enabled
    TMP1075_CONVERSION_RATE conversion_rate; // Conversion rate for the sensors
    TMP1075_FAULT_MEASUREMENT_TRIGGER_COUNT fault_measurement_trigger_count; // Number of fault measurements before triggering an alert
    TMP1075_ALERT_POLARITY alert_polarity; // Polarity of the alert signal
    TMP1075_ALERT_MODE alert_mode; // Mode of the alert signal (e.g., comparator or interrupt)
    TMP1075_SHUTDOWN_MODE shutdown_mode; // Shutdown mode for the sensors

    //low-limit register
    float low_limit; // Low limit for each sensor
    //high-limit register
    float high_limit; // High limit for each sensor

} temp_sense_settings_t;

// Temp Sensor Storage
// static float temp_sense_data[3] = {0.0f, 0.0f, 0.0f};

// Temp Sensor Settings defaults
static temp_sense_settings_t default_temp_sense_settings = {
    .one_shot = OS_MODE_CONTINUOUS, // One-shot mode disabled
    .conversion_rate = CONVERSION_RATE_27D5, //Conversion rate set to 27.5ms
    .fault_measurement_trigger_count = FAULT_MEAS_TRIGGER_COUNT_ONE, // Fault measurement trigger count set to 1
    .alert_polarity =  ALERT_ACTIVE_LOW, // Alert polarity set to active low
    .alert_mode = ALERT_MODE_INTERRUPT, // Alert mode set to Interrupt mode
    .shutdown_mode = SHUTDOWN_MODE_NORMAL, // Shutdown mode disabled (continuous conversion)
    .low_limit = 25, // Low limit set to 0 for all sensors
    .high_limit = 30 // High limit set to maximum
};

/* FUNCTIONS*/
uint8_t TempSense_Init(I2C_HandleTypeDef *hi2c, temp_sense_settings_t* settings);
uint8_t TempSense_InterruptHandler(void);
uint8_t TempSense_EnableSensor(uint8_t sensorNumber);
uint8_t TempSense_DisableSensor(uint8_t sensorNumber);
uint8_t TempSense_ReadSensor(I2C_HandleTypeDef *hi2c, uint16_t address, float *temp);
uint8_t TempSense_ReadAllSensors(void);
uint8_t TempSense_SetSettings(temp_sense_settings_t set, I2C_HandleTypeDef* hi2c, uint16_t address);


#endif /* TEMP_SENSE_H */