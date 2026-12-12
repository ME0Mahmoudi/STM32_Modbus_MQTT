def modbus_crc(data):
    crc = 0xFFFF

    for byte in data:
        crc ^= byte

        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1

    return crc


request = bytes.fromhex("01 03 00 00 00 02")
crc = modbus_crc(request)

print(f"CRC: {crc:04X}")
print(f"Frame: {request.hex(' ').upper()} {crc & 0xFF:02X} {crc >> 8:02X}")

assert crc == 0x0BC4
print("PASS: CRC test successful")