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

#endif
