#include "sim800.h"
#include <string.h>


SIM800_Status SIM800_SendCommand(
    UART_HandleTypeDef *huart,
    const char *command,
    const char *expected_response,
    char *response,
    uint16_t response_size,
    uint32_t timeout_ms
)
{
    uint8_t ch;
    uint16_t index = 0;
    uint32_t start_time;
    uint8_t expected_found = 0;
    uint8_t final_ok_found = 0;

    if (huart == NULL || command == NULL ||
        expected_response == NULL || response == NULL ||
        response_size < 2)
    {
        return SIM800_ERROR;
    }

    response[0] = '\0';

    if (HAL_UART_Transmit(
            huart,
            (uint8_t *)command,
            strlen(command),
            1000) != HAL_OK)
    {
        return SIM800_ERROR;
    }

    uint8_t newline[] = "\r\n";

    if (HAL_UART_Transmit(huart, newline, 2, 1000) != HAL_OK)
    {
        return SIM800_ERROR;
    }

    start_time = HAL_GetTick();

    while ((HAL_GetTick() - start_time) < timeout_ms)
    {
        if (HAL_UART_Receive(huart, &ch, 1, 10) == HAL_OK)
        {
            if (index >= response_size - 1)
            {
                response[index] = '\0';
                return SIM800_BUFFER_FULL;
            }

            response[index++] = (char)ch;
            response[index] = '\0';

            if (strstr(response, "ERROR") != NULL)
            {
                return SIM800_ERROR;
            }

            if (strstr(response, expected_response) != NULL)
            {
                expected_found = 1;
            }

            if (strstr(response, "\r\nOK\r\n") != NULL)
            {
                final_ok_found = 1;
            }

            if (expected_found && final_ok_found)
            {
                return SIM800_OK;
            }
        }
    }

    return SIM800_TIMEOUT;
}
