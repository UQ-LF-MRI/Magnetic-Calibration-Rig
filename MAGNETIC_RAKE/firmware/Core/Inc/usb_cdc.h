#ifndef USB_CDC_H
#define USB_CDC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void     USB_CDC_SendString(const char *str);
void     USB_CDC_SendBytes(const uint8_t *data, uint16_t len);
uint16_t USB_CDC_Available(void);
uint8_t  USB_CDC_ReadByte(uint8_t *byte);

#ifdef __cplusplus
}
#endif

#endif /* USB_CDC_H */
