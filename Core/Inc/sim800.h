#ifndef SIM800_H
#define SIM800_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef enum
{
    SIM800_OK = 0,
    SIM800_ERROR,
    SIM800_TIMEOUT,
    SIM800_BUFFER_FULL
} SIM800_Status;

SIM800_Status SIM800_SendCommand(
    UART_HandleTypeDef *huart,
    const char *command,
    const char *expected_response,
    char *response,
    uint16_t response_size,
    uint32_t timeout_ms
);

#endif
