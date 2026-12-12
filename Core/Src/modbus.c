#include "modbus.h"

uint16_t Modbus_CRC16(uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < length; i++)
    {
        crc ^= data[i];

        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 1)
            {
                crc = (crc >> 1) ^ 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return crc;
}

uint8_t Modbus_BuildReadRequest(
    uint8_t slave_address,
    uint16_t start_address,
    uint16_t quantity,
    uint8_t *frame
)
{
    if (quantity == 0 || quantity > 125)
        return 0;

    frame[0] = slave_address;
    frame[1] = 0x03;
    frame[2] = start_address >> 8;
    frame[3] = start_address & 0xFF;
    frame[4] = quantity >> 8;
    frame[5] = quantity & 0xFF;

    uint16_t crc = Modbus_CRC16(frame, 6);

    frame[6] = crc & 0xFF;
    frame[7] = crc >> 8;

    return 8;
}

Modbus_Status Modbus_ParseReadResponse(
    uint8_t expected_slave,
    uint16_t expected_quantity,
    const uint8_t *response,
    uint16_t response_length,
    uint16_t *registers,
    uint8_t *exception_code
)
{
    if (response == 0 || registers == 0 ||
        expected_quantity == 0 || expected_quantity > 125)
    {
        return MODBUS_INVALID_ARGUMENT;
    }

    if (response_length < 5)
    {
        return MODBUS_INVALID_LENGTH;
    }

    if (response[0] != expected_slave)
    {
        return MODBUS_INVALID_SLAVE;
    }

    // Validate CRC
    uint16_t received_crc =
        response[response_length - 2] |
        ((uint16_t)response[response_length - 1] << 8);

    uint16_t calculated_crc =
        Modbus_CRC16((uint8_t *)response, response_length - 2);

    if (received_crc != calculated_crc)
    {
        return MODBUS_CRC_ERROR;
    }

    // Check Modbus exception response
    if (response[1] == 0x83)
    {
        if (response_length != 5)
        {
            return MODBUS_INVALID_LENGTH;
        }

        if (exception_code != 0)
        {
            *exception_code = response[2];
        }

        return MODBUS_EXCEPTION;
    }

    if (response[1] != 0x03)
    {
        return MODBUS_INVALID_FUNCTION;
    }

    uint16_t expected_length = 5 + (expected_quantity * 2);

    if (response_length != expected_length)
    {
        return MODBUS_INVALID_LENGTH;
    }

    if (response[2] != expected_quantity * 2)
    {
        return MODBUS_INVALID_BYTE_COUNT;
    }

    // Extract 16-bit registers
    for (uint16_t i = 0; i < expected_quantity; i++)
    {
        registers[i] =
            ((uint16_t)response[3 + i * 2] << 8) |
            response[4 + i * 2];
    }

    return MODBUS_OK;
}
