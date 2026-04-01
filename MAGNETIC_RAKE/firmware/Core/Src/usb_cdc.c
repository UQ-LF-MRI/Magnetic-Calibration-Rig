#include "usb_cdc.h"
#include "usbd_cdc_if.h"
#include "stm32g4xx_hal.h"
#include <string.h>

#define USB_CDC_TX_TIMEOUT_MS  500U

void USB_CDC_SendBytes(const uint8_t *data, uint16_t len)
{
    uint32_t start = HAL_GetTick();
    while (CDC_Transmit_FS((uint8_t *)data, len) == USBD_BUSY)
    {
        if ((HAL_GetTick() - start) > USB_CDC_TX_TIMEOUT_MS)
        {
            return;
        }
    }
}

void USB_CDC_SendString(const char *str)
{
    USB_CDC_SendBytes((const uint8_t *)str, (uint16_t)strlen(str));
}

uint16_t USB_CDC_Available(void)
{
    return CDC_RxBufferAvailable();
}

uint8_t USB_CDC_ReadByte(uint8_t *byte)
{
    return CDC_RxBufferGetByte(byte);
}
