#ifndef SENSOR_SCAN_H
#define SENSOR_SCAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"
#include <stdint.h>

#define NUM_SENSORS         41
#define MLX_CMD_EXIT        0x80
#define MLX_CMD_RESET       0xF0
#define MLX_CMD_START_MEAS  0x3E  /* ZYX, no T */
#define MLX_CMD_READ_MEAS   0x4E  /* ZYX, no T */
#define MLX_CMD_NOP         0x00

#define MLX_STATUS_ERROR    0x01  /* ERROR bit */

#define MLX_MEAS_TIMEOUT_MS 1000
#define MLX_XY_UT_PER_LSB   0.157
#define MLX_Z_UT_PER_LSB    0.253
#define MLX_TEMP_LSB_PER_C  45.2f
#define MLX_TEMP_OFFSET_25C 46244

#define CAL_MAGIC           0xCA1B0A4DUL
#define ZERO_MAGIC          0xBEEF0000UL
#define CAL_REPS_PER_DIR    500
#define CAL_REPS_ZERO       500
#define CAL_HELM_FIELD_UT   7000.0f

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} CSPin_t;

typedef struct {
    const char *designator;
    uint8_t     ring;
    float       x_mm;
    float       y_mm;
    float       r_mm;
    float       theta_deg;
    CSPin_t     cs;
} SensorInfo_t;

typedef struct {
    float   bx_uT;
    float   by_uT;
    float   bz_uT;
    float   temp_C;
    uint8_t valid;
} SensorReading_t;

typedef struct __attribute__((packed)) {
    /* Helmholtz-derived gain (permanent, location-independent) */
    float    gain_x;
    float    gain_y;
    float    gain_z;

    /* Lab ambient at calibration time (from zero-current step) */
    float    offset_bx_uT;
    float    offset_by_uT;
    float    offset_bz_uT;
    float    offset_mag_uT;

    /* Derived diagnostics */
    float    mean_fwd_mag_uT;
    float    mean_rev_mag_uT;
    float    applied_field_uT;

    uint16_t valid_zero;
    uint16_t valid_fwd;
    uint16_t valid_rev;
} SensorCalOffset_t;

typedef struct __attribute__((packed)) {
    uint32_t         magic;
    uint32_t         timestamp;
    uint32_t         reps_per_direction;
    SensorCalOffset_t sensors[NUM_SENSORS];
} CalibrationData_t;

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t timestamp;
    uint32_t reps;
    float    bx_uT[NUM_SENSORS];
    float    by_uT[NUM_SENSORS];
    float    bz_uT[NUM_SENSORS];
    uint16_t valid[NUM_SENSORS];
} AmbientZero_t;

extern const SensorInfo_t sensor_table[NUM_SENSORS];

void            SensorScan_Init(SPI_HandleTypeDef *hspi);
uint8_t         SensorScan_ReadOne(uint8_t idx, SensorReading_t *out);
void            SensorScan_TriggerAll(void);
void            SensorScan_ReadAll(SensorReading_t *readings, uint32_t num_readings);
CalibrationData_t *SensorScan_GetCalData(void);
AmbientZero_t     *SensorScan_GetAmbientZero(void);
uint8_t         SensorScan_IsCorrectEnabled(void);
void            SensorScan_SetCorrectEnabled(uint8_t enable);
uint8_t         SensorScan_RegCheck(uint8_t report_all);
void            SensorScan_Diag(void);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_SCAN_H */
