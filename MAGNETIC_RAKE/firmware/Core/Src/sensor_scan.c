#include "sensor_scan.h"
#include "usb_cdc.h"
#include "stm32g4xx_hal_def.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static SPI_HandleTypeDef *spi_handle;
static CalibrationData_t cal_data;
static AmbientZero_t ambient_zero;
static uint8_t apply_correction = 0;

/* ── 41-sensor table (from rebuild-context.md §6) ──────────────────── */
const SensorInfo_t sensor_table[NUM_SENSORS] = {
    /* ── Centre ──────────────────────────────────────────────────────── */
    /*  0 */ { "U13",       0, 160.0000f, 160.0000f,   0.000f,   0.0f, { GPIOF, GPIO_PIN_0   } },
    /* ── Bank A (rings 1-5) ──────────────────────────────────────────── */
    /*  1 */ { "U3_SENS-A", 5, 272.5000f, 160.0000f, 112.500f,   0.0f, { GPIOA, GPIO_PIN_1   } },
    /*  2 */ { "U4_SENS-A", 4, 250.0000f, 160.0000f,  90.000f,   0.0f, { GPIOA, GPIO_PIN_2   } },
    /*  3 */ { "U5_SENS-A", 3, 227.5000f, 160.0000f,  67.500f,   0.0f, { GPIOA, GPIO_PIN_3   } },
    /*  4 */ { "U6_SENS-A", 2, 205.0000f, 160.0000f,  45.000f,   0.0f, { GPIOA, GPIO_PIN_4   } },
    /*  5 */ { "U7_SENS-A", 1, 182.5000f, 160.0000f,  22.500f,   0.0f, { GPIOA, GPIO_PIN_8   } },
    /*  6 */ { "U8_SENS-A", 1, 137.5000f, 160.0000f,  22.500f, 180.0f, { GPIOA, GPIO_PIN_9   } },
    /*  7 */ { "U9_SENS-A", 2, 115.0000f, 160.0000f,  45.000f, 180.0f, { GPIOA, GPIO_PIN_10  } },
    /*  8 */ { "U10_SENS-A",3,  92.5000f, 160.0000f,  67.500f, 180.0f, { GPIOA, GPIO_PIN_15  } },
    /*  9 */ { "U11_SENS-A",4,  70.0000f, 160.0000f,  90.000f, 180.0f, { GPIOB, GPIO_PIN_0   } },
    /* 10 */ {"U12_SENS-A",5,  47.5000f, 160.0000f, 112.500f, 180.0f, { GPIOB, GPIO_PIN_1   } },
    /* ── Bank B (rings 1-5) ──────────────────────────────────────────── */
    /* 11 */ { "U3_SENS-B", 5, 160.0000f, 272.5000f, 112.500f,  90.0f, { GPIOB, GPIO_PIN_2  } },
    /* 12 */ { "U4_SENS-B", 4, 160.0000f, 250.0000f,  90.000f,  90.0f, { GPIOB, GPIO_PIN_3  } },
    /* 13 */ { "U5_SENS-B", 3, 160.0000f, 227.5000f,  67.500f,  90.0f, { GPIOB, GPIO_PIN_5  } },
    /* 14 */ { "U6_SENS-B", 2, 160.0000f, 205.0000f,  45.000f,  90.0f, { GPIOB, GPIO_PIN_6  } },
    /* 15 */ { "U7_SENS-B", 1, 160.0000f, 182.5000f,  22.500f,  90.0f, { GPIOB, GPIO_PIN_7  } },
    /* 16 */ { "U8_SENS-B", 1, 160.0000f, 137.5000f,  22.500f, 270.0f, { GPIOB, GPIO_PIN_8  } },
    /* 17 */ { "U9_SENS-B", 2, 160.0000f, 115.0000f,  45.000f, 270.0f, { GPIOB, GPIO_PIN_9  } },
    /* 18 */ { "U10_SENS-B",3, 160.0000f,  92.5000f,  67.500f, 270.0f, { GPIOB, GPIO_PIN_10 } },
    /* 19 */ { "U11_SENS-B",4, 160.0000f,  70.0000f,  90.000f, 270.0f, { GPIOB, GPIO_PIN_11 } },
    /* 20 */ { "U12_SENS-B",5, 160.0000f,  47.5000f, 112.500f, 270.0f, { GPIOB, GPIO_PIN_12 } },
    /* ── Bank C (rings 1-5) ──────────────────────────────────────────── */
    /* 21 */ { "U3_SENS-C", 5, 239.5495f, 239.5495f, 112.500f,  45.0f, { GPIOB, GPIO_PIN_13 } },
    /* 22 */ { "U4_SENS-C", 4, 223.6396f, 223.6396f,  90.000f,  45.0f, { GPIOB, GPIO_PIN_14 } },
    /* 23 */ { "U5_SENS-C", 3, 207.7297f, 207.7297f,  67.500f,  45.0f, { GPIOB, GPIO_PIN_15 } },
    /* 24 */ { "U6_SENS-C", 2, 191.8198f, 191.8198f,  45.000f,  45.0f, { GPIOC, GPIO_PIN_0  } },
    /* 25 */ { "U7_SENS-C", 1, 175.9099f, 175.9099f,  22.500f,  45.0f, { GPIOC, GPIO_PIN_1  } },
    /* 26 */ { "U8_SENS-C", 1, 144.0901f, 144.0901f,  22.500f, 225.0f, { GPIOC, GPIO_PIN_2  } },
    /* 27 */ { "U9_SENS-C", 2, 128.1802f, 128.1802f,  45.000f, 225.0f, { GPIOC, GPIO_PIN_3  } },
    /* 28 */ { "U10_SENS-C",3, 112.2703f, 112.2703f,  67.500f, 225.0f, { GPIOC, GPIO_PIN_4  } },
    /* 29 */ { "U11_SENS-C",4,  96.3604f,  96.3604f,  90.000f, 225.0f, { GPIOC, GPIO_PIN_5  } },
    /* 30 */ { "U12_SENS-C",5,  80.4505f,  80.4505f, 112.500f, 225.0f, { GPIOC, GPIO_PIN_6  } },
    /* ── Bank D (rings 1-5) ──────────────────────────────────────────── */
    /* 31 */ { "U3_SENS-D", 5,  80.4505f, 239.5495f, 112.500f, 135.0f, { GPIOC, GPIO_PIN_7  } },
    /* 32 */ { "U4_SENS-D", 4,  96.3604f, 223.6396f,  90.000f, 135.0f, { GPIOC, GPIO_PIN_8  } },
    /* 33 */ { "U5_SENS-D", 3, 112.2703f, 207.7297f,  67.500f, 135.0f, { GPIOC, GPIO_PIN_9  } },
    /* 34 */ { "U6_SENS-D", 2, 128.1802f, 191.8198f,  45.000f, 135.0f, { GPIOC, GPIO_PIN_10 } },
    /* 35 */ { "U7_SENS-D", 1, 144.0901f, 175.9099f,  22.500f, 135.0f, { GPIOC, GPIO_PIN_11 } },
    /* 36 */ { "U8_SENS-D", 1, 175.9099f, 144.0901f,  22.500f, 315.0f, { GPIOC, GPIO_PIN_12 } },
    /* 37 */ { "U9_SENS-D", 2, 191.8198f, 128.1802f,  45.000f, 315.0f, { GPIOC, GPIO_PIN_13 } },
    /* 38 */ { "U10_SENS-D",3, 207.7297f, 112.2703f,  67.500f, 315.0f, { GPIOC, GPIO_PIN_14 } },
    /* 39 */ { "U11_SENS-D",4, 223.6396f,  96.3604f,  90.000f, 315.0f, { GPIOC, GPIO_PIN_15 } },
    /* 40 */ { "U12_SENS-D",5, 239.5495f,  80.4505f, 112.500f, 315.0f, { GPIOD, GPIO_PIN_2  } },
};

#define TRIG_GPIO_PORT GPIOA
#define TRIG_PIN GPIO_PIN_0

/* ── Register configuration ────────────────────────────────────────── */
typedef struct {
    uint8_t  reg;
    uint16_t value;
    const char *desc;
} RegConfig_t;

#define NUM_REG_CONFIGS 3
static const RegConfig_t reg_configs[NUM_REG_CONFIGS] = {
    { 0x00, 0x007C, "GAIN/HALLCONF" },
    { 0x01, 0xCBDF, "BURST/TRIG"    },
    { 0x02, 0x0000, "RES/OSR/FILT"  },
};

/* Per-sensor register verification result (set during init, queryable later) */
static uint8_t reg_verify_ok[NUM_SENSORS];   /* 1 = all regs verified OK */
static uint16_t reg_readback[NUM_SENSORS][NUM_REG_CONFIGS]; /* last readback values */

/* ── Low-level SPI helpers ─────────────────────────────────────────── */

static inline void cs_low(uint8_t idx)
{
    HAL_GPIO_WritePin(sensor_table[idx].cs.port, sensor_table[idx].cs.pin, GPIO_PIN_RESET);
}

static inline void cs_high(uint8_t idx)
{
    HAL_GPIO_WritePin(sensor_table[idx].cs.port, sensor_table[idx].cs.pin, GPIO_PIN_SET);
}

static uint8_t mlx_transfer_byte(uint8_t tx)
{
    uint8_t tx_buff[2] = {tx, 0x00};
    uint8_t rx[2];
    HAL_SPI_TransmitReceive(spi_handle, tx_buff, rx, 2, 50);
    return rx[1];
}
static uint8_t mlx_write_register(uint8_t idx, uint8_t reg, uint16_t value) {
    uint8_t tx_buff[5] = {0x60, (value >> 8) & 0xFF, value & 0xFF, reg << 2, 0x00};
    uint8_t rx_buff[5];
    cs_low(idx);
    HAL_SPI_TransmitReceive(spi_handle, tx_buff, rx_buff, 5, 50);
    cs_high(idx);
    return rx_buff[4];
}

static uint16_t mlx_read_register(uint8_t idx, uint8_t reg) {
    uint8_t rx_buff[5] = {0};
    uint8_t tx_buff[5] = {0x50, reg << 2, 0x00, 0x00, 0x00};
    cs_low(idx);
    HAL_SPI_TransmitReceive(spi_handle, tx_buff, rx_buff, 5, 50);
    cs_high(idx);
    return ((uint16_t)rx_buff[3] << 8) | rx_buff[4];
}

static void mlx_reset(uint8_t idx)
{
    uint8_t status = 0;
    HAL_GPIO_WritePin(TRIG_GPIO_PORT, TRIG_PIN, GPIO_PIN_RESET);

    /* EX first — ensure device is in idle mode before reset */
    cs_low(idx);
    status = mlx_transfer_byte(MLX_CMD_EXIT);
    cs_high(idx);
    HAL_Delay(1);

    cs_low(idx);
    status = mlx_transfer_byte(MLX_CMD_RESET);
    cs_high(idx);
    HAL_Delay(10);

    (void)status;

    /* Write and verify each configuration register */
    reg_verify_ok[idx] = 1;
    for (uint8_t r = 0; r < NUM_REG_CONFIGS; r++)
    {
        mlx_write_register(idx, reg_configs[r].reg, reg_configs[r].value);
        HAL_Delay(2);
        uint16_t readback = mlx_read_register(idx, reg_configs[r].reg);
        HAL_Delay(2);
        reg_readback[idx][r] = readback;

        if (readback != reg_configs[r].value)
        {
            reg_verify_ok[idx] = 0;
        }
    }
    
}

static void mlx_start_measurement(uint8_t idx)
{
    cs_low(idx);
    uint8_t status = mlx_transfer_byte(MLX_CMD_START_MEAS);
    cs_high(idx);

    if (status & MLX_STATUS_ERROR)
    {
        char buf[128];
        snprintf(buf, sizeof(buf), "MEAS_ERR,%u,%s,0x%02X\r\n",
             idx, sensor_table[idx].designator, status);
        USB_CDC_SendString(buf);
    }
}

static uint8_t mlx_read_measurement(uint8_t idx, int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t tx_buf[8] = { MLX_CMD_READ_MEAS, 0, 0, 0, 0, 0, 0, 0 };
    uint8_t rx_buf[8] = { 0 };

    cs_low(idx);
    HAL_SPI_TransmitReceive(spi_handle, tx_buf, rx_buf, 8, 50);
    cs_high(idx);

    uint8_t status = rx_buf[1];
    *x = (int16_t)((rx_buf[2] << 8) | rx_buf[3]);
    *y = (int16_t)((rx_buf[4] << 8) | rx_buf[5]);
    *z = (int16_t)((rx_buf[6] << 8) | rx_buf[7]);

    return status;
}

/* ── Public API ────────────────────────────────────────────────────── */

void SensorScan_Init(SPI_HandleTypeDef *hspi)
{
    spi_handle = hspi;

    memset(&cal_data, 0, sizeof(cal_data));
    memset(&ambient_zero, 0, sizeof(ambient_zero));
    memset(reg_verify_ok, 0, sizeof(reg_verify_ok));
    memset(reg_readback, 0, sizeof(reg_readback));

    /* Ensure all CS lines are idle-high before any communication */
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
        cs_high(i);

    /* Wait for MLX90393 POR to complete (~1.5 ms typ) */
    HAL_Delay(5);

    for (uint8_t i = 0; i < NUM_SENSORS; i++)
        mlx_reset(i);

    HAL_Delay(50);

    /* Report register verification results over VCP */
    char buf[128];
    uint8_t fail_count = 0;
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        for (uint8_t r = 0; r < NUM_REG_CONFIGS; r++)
        {
            if (reg_readback[i][r] != reg_configs[r].value)
            {
                snprintf(buf, sizeof(buf),
                    "REG_ERR,%u,%s,%u,%s,0x%04X,0x%04X\r\n",
                    i, sensor_table[i].designator,
                    reg_configs[r].reg, reg_configs[r].desc,
                    reg_configs[r].value, reg_readback[i][r]);
                USB_CDC_SendString(buf);
            }

        }
    }
}

uint8_t SensorScan_ReadOne(uint8_t idx, SensorReading_t *out)
{
    if (idx >= NUM_SENSORS)
    {
        out->valid = 0;
        return 0;
    }

    mlx_start_measurement(idx);

    /* In TRIG mode, sensor waits for rising edge on TRIG pin */
    HAL_GPIO_WritePin(TRIG_GPIO_PORT, TRIG_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(TRIG_GPIO_PORT, TRIG_PIN, GPIO_PIN_RESET);

    /* Wait for conversion to complete */
    HAL_Delay(MLX_MEAS_TIMEOUT_MS);

    int16_t x_raw, y_raw, z_raw;
    mlx_read_measurement(idx, &x_raw, &y_raw, &z_raw);

    out->bx_uT  = (float)x_raw * MLX_XY_UT_PER_LSB;
    out->by_uT  = (float)y_raw * MLX_XY_UT_PER_LSB;
    out->bz_uT  = (float)z_raw * MLX_Z_UT_PER_LSB;
    out->temp_C  = 0.0f;

    if (x_raw == 0 && y_raw == 0 && z_raw == 0)
    {
        out->valid = 0;
        return 0;
    }

    out->valid = 1;
    return 1;
}

void SensorScan_TriggerAll(void)
{
    /* Arm each sensor — in TRIG mode they wait for rising edge */
    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        mlx_start_measurement(i);
    }

    /* TRIG rising edge starts conversion on all sensors simultaneously */
    HAL_GPIO_WritePin(TRIG_GPIO_PORT, TRIG_PIN, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_GPIO_WritePin(TRIG_GPIO_PORT, TRIG_PIN, GPIO_PIN_RESET);
}

void SensorScan_ReadAll(SensorReading_t *readings, uint32_t num_readings)
{
    uint32_t count = (num_readings < NUM_SENSORS) ? num_readings : NUM_SENSORS;

    /* Trigger all sensors simultaneously */
    SensorScan_TriggerAll();

    HAL_Delay(2000); //Wait for sensors to complete measurement

    /* Read all results — mark invalid if all XYZ are zero */
    for (uint32_t i = 0; i < count; i++)
    {
        int16_t x_raw, y_raw, z_raw;
        mlx_read_measurement(i, &x_raw, &y_raw, &z_raw);

        readings[i].bx_uT  = ((float)x_raw) * MLX_XY_UT_PER_LSB;
        readings[i].by_uT  = (float)y_raw * MLX_XY_UT_PER_LSB;
        readings[i].bz_uT  = (float)z_raw * MLX_Z_UT_PER_LSB;
        readings[i].temp_C  = 0.0f;

        if (x_raw == 0 && y_raw == 0 && z_raw == 0)
        {
            readings[i].valid = 0;
        }
        else
        {
            readings[i].valid = 1;
        }
    }

    /* Apply calibration correction if enabled and data is valid */
    if (apply_correction &&
        cal_data.magic == CAL_MAGIC &&
        ambient_zero.magic == ZERO_MAGIC)
    {
        for (uint32_t i = 0; i < count; i++)
        {
            if (!readings[i].valid)
                continue;
            if (cal_data.sensors[i].gain_x != 0.0f)
                readings[i].bx_uT = (readings[i].bx_uT - ambient_zero.bx_uT[i]) / cal_data.sensors[i].gain_x;
            if (cal_data.sensors[i].gain_y != 0.0f)
                readings[i].by_uT = (readings[i].by_uT - ambient_zero.by_uT[i]) / cal_data.sensors[i].gain_y;
            if (cal_data.sensors[i].gain_z != 0.0f)
                readings[i].bz_uT = (readings[i].bz_uT - ambient_zero.bz_uT[i]) / cal_data.sensors[i].gain_z;
        }
    }
}

CalibrationData_t *SensorScan_GetCalData(void)
{
    return &cal_data;
}

AmbientZero_t *SensorScan_GetAmbientZero(void)
{
    return &ambient_zero;
}

uint8_t SensorScan_IsCorrectEnabled(void)
{
    return apply_correction;
}

void SensorScan_SetCorrectEnabled(uint8_t enable)
{
    apply_correction = enable ? 1 : 0;
}

uint8_t SensorScan_RegCheck(uint8_t report_all)
{
    char buf[128];
    uint8_t total_errors = 0;

    USB_CDC_SendString("REG_CHECK_START\r\n");

    for (uint8_t i = 0; i < NUM_SENSORS; i++)
    {
        for (uint8_t r = 0; r < NUM_REG_CONFIGS; r++)
        {
            /* Re-read the register live */
            uint16_t readback = mlx_read_register(i, reg_configs[r].reg);
            reg_readback[i][r] = readback;

            if (readback != reg_configs[r].value)
            {
                snprintf(buf, sizeof(buf),
                    "REG_ERR,%u,%s,%u,%s,0x%04X,0x%04X\r\n",
                    i, sensor_table[i].designator,
                    reg_configs[r].reg, reg_configs[r].desc,
                    reg_configs[r].value, readback);
                USB_CDC_SendString(buf);
                reg_verify_ok[i] = 0;
                total_errors++;
            }
            else if (report_all)
            {
                snprintf(buf, sizeof(buf),
                    "REG_OK,%u,%s,%u,%s,0x%04X\r\n",
                    i, sensor_table[i].designator,
                    reg_configs[r].reg, reg_configs[r].desc,
                    readback);
                USB_CDC_SendString(buf);
            }
        }
    }

    snprintf(buf, sizeof(buf), "REG_CHECK_DONE,%u,%u\r\n",
             (unsigned)(NUM_SENSORS * NUM_REG_CONFIGS), total_errors);
    USB_CDC_SendString(buf);

    return total_errors;
}

void SensorScan_Diag(void)
{
    char buf[128];
    SPI_TypeDef *spi = spi_handle->Instance;
    const uint8_t idx = 0; /* test sensor 0 — PA0 CS */

    /* ── SPI register dump ─────────────────────────────────────────── */
    snprintf(buf, sizeof(buf),
             "SPI CR1=0x%04lX CR2=0x%04lX SR=0x%04lX\r\n",
             (unsigned long)spi->CR1,
             (unsigned long)spi->CR2,
             (unsigned long)spi->SR);
    USB_CDC_SendString(buf);

    snprintf(buf, sizeof(buf),
             "Sensor %d (%s) CS=P%c%d\r\n",
             idx, sensor_table[idx].designator,
             (sensor_table[idx].cs.port == GPIOA) ? 'A' :
             (sensor_table[idx].cs.port == GPIOB) ? 'B' : 'C',
             __builtin_ctz(sensor_table[idx].cs.pin));
    USB_CDC_SendString(buf);

    /* ── Test 1: 1-byte NOP (status simultaneous w/ cmd) ───────────── */
    {
        uint8_t tx = 0x00, rx = 0xAA;
        cs_low(idx);
        HAL_StatusTypeDef rc = HAL_SPI_TransmitReceive(spi_handle, &tx, &rx, 1, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "NOP  1B: hal=%d rx=%02X\r\n", rc, rx);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 2: 2-byte NOP (status on byte 2) ────────────────────── */
    {
        uint8_t tx[2] = {0x00, 0x00};
        uint8_t rx[2] = {0xAA, 0xAA};
        cs_low(idx);
        HAL_StatusTypeDef rc = HAL_SPI_TransmitReceive(spi_handle, tx, rx, 2, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "NOP  2B: hal=%d rx=%02X %02X\r\n", rc, rx[0], rx[1]);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 3: EX (exit) command ─────────────────────────────────── */
    {
        uint8_t tx = 0x80, rx = 0xAA;
        cs_low(idx);
        HAL_SPI_TransmitReceive(spi_handle, &tx, &rx, 1, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "EX:      rx=%02X\r\n", rx);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 4: RT (reset) command ────────────────────────────────── */
    {
        uint8_t tx = 0xF0, rx = 0xAA;
        cs_low(idx);
        HAL_SPI_TransmitReceive(spi_handle, &tx, &rx, 1, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "RT:      rx=%02X\r\n", rx);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(5);

    /* ── Test 5: NOP after reset ───────────────────────────────────── */
    {
        uint8_t tx = 0x00, rx = 0xAA;
        cs_low(idx);
        HAL_SPI_TransmitReceive(spi_handle, &tx, &rx, 1, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "NOP post-RT: rx=%02X\r\n", rx);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 6: RR register 0 — 4 bytes ──────────────────────────── */
    {
        uint8_t tx[4] = {0x50, 0x00, 0x00, 0x00};
        uint8_t rx[4] = {0xAA, 0xAA, 0xAA, 0xAA};
        cs_low(idx);
        HAL_StatusTypeDef rc = HAL_SPI_TransmitReceive(spi_handle, tx, rx, 4, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "RR0 4B:  hal=%d rx=%02X %02X %02X %02X\r\n",
                 rc, rx[0], rx[1], rx[2], rx[3]);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 7: RR register 0 — 5 bytes (response offset by 1?) ── */
    {
        uint8_t tx[5] = {0x50, 0x00, 0x00, 0x00, 0x00};
        uint8_t rx[5] = {0xAA, 0xAA, 0xAA, 0xAA, 0xAA};
        cs_low(idx);
        HAL_StatusTypeDef rc = HAL_SPI_TransmitReceive(spi_handle, tx, rx, 5, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "RR0 5B:  hal=%d rx=%02X %02X %02X %02X %02X\r\n",
                 rc, rx[0], rx[1], rx[2], rx[3], rx[4]);
        USB_CDC_SendString(buf);
    }
    HAL_Delay(1);

    /* ── Test 8: loopback (short PA7-MOSI to PA6-MISO to verify) ── */
    {
        uint8_t tx = 0xA5, rx = 0xAA;
        cs_low(idx);
        HAL_SPI_TransmitReceive(spi_handle, &tx, &rx, 1, 100);
        cs_high(idx);
        snprintf(buf, sizeof(buf), "LOOP:    tx=%02X rx=%02X %s\r\n",
                 tx, rx, (rx == tx) ? "OK" : "MISMATCH");
        USB_CDC_SendString(buf);
    }

    USB_CDC_SendString("If all FF: short MOSI(PA7)<->MISO(PA6) and rerun\r\n");
    USB_CDC_SendString("Loopback OK = SPI HW works, check sensor wiring\r\n");
    USB_CDC_SendString("Loopback FAIL = check PA5/6/7 AF mapping\r\n");
}
