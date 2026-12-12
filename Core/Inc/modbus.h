#ifndef MODBUS_H
#define MODBUS_H

#include <stdint.h>

uint16_t Modbus_CRC16(uint8_t *data, uint16_t length);

uint8_t Modbus_BuildReadRequest(
    uint8_t slave_address,
    uint16_t start_address,
    uint16_t quantity,
    uint8_t *frame
);

typedef enum
{
    MODBUS_OK = 0,
    MODBUS_INVALID_ARGUMENT,
    MODBUS_INVALID_LENGTH,
    MODBUS_INVALID_SLAVE,
    MODBUS_INVALID_FUNCTION,
    MODBUS_INVALID_BYTE_COUNT,
    MODBUS_CRC_ERROR,
    MODBUS_EXCEPTION
} Modbus_Status;

Modbus_Status Modbus_ParseReadResponse(
    uint8_t expected_slave,
    uint16_t expected_quantity,
    const uint8_t *response,
    uint16_t response_length,
    uint16_t *registers,
    uint8_t *exception_code
);

#endif
