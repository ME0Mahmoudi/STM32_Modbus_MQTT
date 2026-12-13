
from pymodbus.server import StartTcpServer
from pymodbus.datastore import (
    ModbusSequentialDataBlock,
    ModbusSlaveContext,
    ModbusServerContext,
)

# Holding registers:
# Register 0: Temperature = 25
# Register 1: Voltage = 120 (12.0 V)

store = ModbusSlaveContext(
    hr=ModbusSequentialDataBlock(1, [25, 120])
)

context = ModbusServerContext(
    slaves=store,
    single=True
)

print("Modbus TCP Slave started")
print("Address: 127.0.0.1:5020")
print("Slave ID: 1")
print("Holding Registers: [25, 120]")

StartTcpServer(
    context=context,
    address=("127.0.0.1", 5020)
)
