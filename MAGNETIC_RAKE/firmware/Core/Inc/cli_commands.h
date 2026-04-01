#ifndef CLI_COMMANDS_H
#define CLI_COMMANDS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"

void CLI_Init(void);
void CLI_Process(void);
void CLI_ReceiveChar(char c);

#ifdef __cplusplus
}
#endif

#endif /* CLI_COMMANDS_H */
