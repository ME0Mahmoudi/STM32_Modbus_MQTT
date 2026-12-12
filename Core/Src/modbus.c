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
