//
// Created by uqhkrek on 9/07/2025.
//

#ifndef DAC_H
#define DAC_H
#include "stm32g4xx_hal_spi.h"

// /* COMMAND DEFINITIONS */
// #define DAC_CMD_NOOP 0x00
// #define DAC_CMD_WRITE_TO_INPUT_REGISTER_N 0x01
// #define DAC_UPDATE_DAC_REGISTER_N_WITH_CONTENTS_OF_INPUT_M 0x02
// #define DAC_WRITE_AND_UPDATE_DAC_CHANNEL_N 0x03
// #define DAC_POWER_OFF_ON 0x04
// #define DAC_HARDWARE_LDAC_MASK 0x05
// #define DAC_SOFTWARE_RESET 0x06
// #define DAC_SETUP_DAISYC 0x08
// #define DAC_SETUP_READBACK 0x09
//
// /* ENUM DEFINITION */
// typedef enum DAC_ADDRESSES {
//     DAC_A = 0x01,
//     DAC_B = 0x08,
//     DAC_A_B = 0x09
// } DAC_ADDRESSES;
//
// typedef enum DAC_POWER_MODES {
//     DAC_POWER_NORMAL = 0x00,
//     DAC_1K_PULLDOWN = 0x01,
//     DAC_100K_PULLDOWN = 0x02,
//     DAC_THREE_STATE_
// } DAC_POWER_MODES;
//
// /* Function Prototypes */
// uint8_t DAC_Init(SPI_HandleTypeDef *hspi);
//
// uint8_t DAC_WriteToInputRegister(SPI_HandleTypeDef* hSPI,uint8_t channel, uint16_t value);
//
// uint8_t DAC_UpdateDACRegister(SPI_HandleTypeDef* hSPI,uint8_t channel, uint16_t input_register);
//
// uint8_t DAC_WriteAndUpdate(SPI_HandleTypeDef* hSPI,uint8_t channel, uint16_t value);
//
// uint8_t DAC_SetPowerMode(SPI_HandleTypeDef* hSPI,  DAC_POWER_MODES modes[2]);
//
// uint8_t DAC_SetHardwareLDACMask(SPI_HandleTypeDef* hSPI,uint8_t mask);
//
// uint8_t DAC_Software_Reset(SPI_HandleTypeDef* hSPI);
//
// uint8_t DAC_SetupDaisyChain(SPI_HandleTypeDef* hSPI,uint8_t mode);
//
// uint8_t DAC_SetupReadback(SPI_HandleTypeDef* hSPI,uint8_t mode);
//
// uint8_t DAC_SendCommand(SPI_HandleTypeDef* hSPI,uint8_t cmd, uint16_t data);

#endif //DAC_H
