
from pymodbus.client import ModbusTcpClient

client = ModbusTcpClient(
    "127.0.0.1",
    port=5020,
    timeout=3
)

try:
    print("Connecting to Modbus Slave...")

    if not client.connect():
        print("ERROR: Connection failed")
        raise SystemExit(1)

    print("Connected successfully")

    result = client.read_holding_registers(
        address=0,
        count=2,
        slave=1
    )

    if result.isError():
        print("Modbus read error:", result)
    else:
        temperature = result.registers[0]
        voltage = result.registers[1] / 10.0

        print("Temperature:", temperature, "C")
        print("Voltage:", voltage, "V")
        print("PASS: Modbus communication successful")

finally:
    client.close()
