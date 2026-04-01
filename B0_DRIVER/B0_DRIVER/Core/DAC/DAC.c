// //
// // Created by uqhkrek on 9/07/2025.
// //
#include "DAC.h"
//
//
// uint8_t DAC_General_Write(SPI_HandleTypeDef* hSPI, uint8_t address, uint8_t command, uint16_t value) {
//     uint8_t transmit[3] = {0,0,0};
//     transmit[0] = command << 4 | address;
//     transmit[1] = value & 0xFF;
//     transmit[2] = value >> 8;
//     HAL_StatusTypeDef result = HAL_SPI_Transmit(hSPI, transmit, 3, 1000);
//     if (result == HAL_OK) {
//         return 0;
//     } else {
//         return 1;
//     }
// }
//
// uint8_t DAC_Init(SPI_HandleTypeDef* hSPI) {
//     // Reset DAC
//     DAC_Software_Reset(hSPI);
//     // Set Power mode on for both DACs
//     DAC_POWER_MODES modes[2] = {DAC_POWER_NORMAL, DAC_POWER_NORMAL};
//     DAC_SetPowerMode(hSPI, modes);
//
//     //TODO REMOVE - Attempt to set both to half for shits and giggs
//     DAC_UpdateDACRegister(hSPI, DAC_A_B, 0x00FF);
// }
//
// uint8_t DAC_Update_DAC_Register_With_Contents_Of_Input_Register(SPI_HandleTypeDef* hSPI, uint8_t address, uint16_t value) {
//     return DAC_General_Write(hSPI, address, DAC_UPDATE_DAC_REGISTER_N_WITH_CONTENTS_OF_INPUT_M, value);
// }
//
// uint8_t DAC_UpdateDACRegister(SPI_HandleTypeDef* hSPI, uint8_t address, uint16_t value) {
//     return DAC_General_Write(hSPI, address, DAC_WRITE_AND_UPDATE_DAC_CHANNEL_N, value);
// }
//
// uint8_t DAC_SetPowerMode(SPI_HandleTypeDef* hSPI, DAC_POWER_MODES modes[2]) {
//     uint16_t value = modes[0] << 6 | 0x0F << 5 | modes[1];
//     //send command - note address don't care (see datasheet pp.21)
//     return DAC_General_Write(hSPI, 0x00, DAC_POWER_OFF_ON, value);
// }
//
// uint8_t DAC_Hardware_LDAC_Mask(SPI_HandleTypeDef* hSPI, uint8_t address, uint8_t mask) {
//     return DAC_General_Write(hSPI, address, DAC_HARDWARE_LDAC_MASK, (uint16_t) mask);
// }
//
// uint8_t DAC_Software_Reset(SPI_HandleTypeDef* hSPI) {
//     return DAC_General_Write(hSPI, 0x00, DAC_SOFTWARE_RESET, 0);
// }
//
//
//
//
//
//
//
