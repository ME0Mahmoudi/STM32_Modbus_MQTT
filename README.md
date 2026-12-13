# STM32F1 Modbus-to-MQTT Gateway

A prototype IoT gateway based on **STM32F1** and **SIM800**, designed to collect data from Modbus RTU devices and publish telemetry to an MQTT broker over a cellular network.

## 1. Project Overview

The goal of this project is to implement an embedded gateway that:

1. Reads data from a Modbus RTU slave using STM32F1.
2. Validates Modbus responses, including CRC16.
3. Communicates with a SIM800 GSM/GPRS module through UART and AT commands.
4. Establishes a GPRS connection.
5. Connects to an MQTT broker and publishes telemetry data.

### Target Architecture

```text
+----------------------+
|   Modbus RTU Slave   |
|  (Sensors / Device)  |
+----------+-----------+
           |
           | UART / RS-485
           | Modbus RTU
           |
+----------v-----------+
|      STM32F103       |
|                      |
|  Modbus RTU Master   |
|  Data Processing     |
|  MQTT Gateway Logic  |
+----------+-----------+
           |
           | UART1 / AT Commands
           |
+----------v-----------+
|       SIM800         |
|     GSM / GPRS       |
+----------+-----------+
           |
           | Cellular Network
           |
+----------v-----------+
|     MQTT Broker      |
+----------------------+
```

The STM32 acts as the Modbus master and the external Modbus device acts as the slave.

## 2. Hardware and Communication Interfaces

### MCU

- MCU: STM32F103C8
- Development environment: STM32CubeIDE
- Firmware framework: STM32 HAL

### UART Configuration

Two UART peripherals are configured:

| Peripheral | TX Pin | RX Pin | Baud Rate | Purpose |
|---|---|---|---|---|
| USART1 | PA9 | PA10 | 9600 | SIM800 communication |
| USART2 | PA2 | PA3 | 9600 | Modbus RTU communication |

Both interfaces are configured for asynchronous UART communication, typically using 8 data bits, no parity, and 1 stop bit (8N1).

**Important:** UART pins must be connected TX-to-RX and RX-to-TX.

For a real Modbus RTU RS-485 network, an external RS-485 transceiver is required. UART alone is not an RS-485 physical interface. Depending on the transceiver, DE/RE direction control may also be required.

## 3. Modbus RTU

The STM32 operates as a Modbus RTU master and periodically reads Holding Registers from slave address `1`.

### Current Register Map

| Register | Meaning | Data Format | Example |
|---|---|---|---|
| HR0 | Temperature | Integer | 25 °C |
| HR1 | Voltage | Value × 10 | 120 = 12.0 V |
| HR2 | Device Status | Integer | 1 |

The firmware uses Modbus Function Code `0x03` (Read Holding Registers).

### Modbus Features

- CRC16 calculation (Modbus polynomial `0xA001`)
- Read Holding Registers request generation
- Response validation
- Slave address and function code validation
- Byte count and response length validation
- CRC error detection
- Modbus exception response handling
- Register extraction

Modbus CRC is used for transmission error detection. It does not provide encryption or authentication.

## 4. SIM800 and MQTT

The SIM800 module is controlled through USART1 using AT commands.

The firmware includes the following operations:

- Basic modem communication (`AT`)
- SIM card readiness check (`AT+CPIN?`)
- Network registration check (`AT+CREG?`)
- GPRS attachment check (`AT+CGATT?`)
- GPRS bearer configuration and activation
- MQTT configuration and connection
- Telemetry publishing

The current implementation uses the SIM800 internal MQTT AT command interface, including commands such as:

- `AT+SMCONF`
- `AT+SMCONN`
- `AT+SMPUB`

### MQTT Configuration

Current demonstration settings:

| Parameter | Value |
|---|---|
| Broker | `test.mosquitto.org` |
| Port | `1883` |
| Client ID | `stm32-device001` |
| Topic | `interview-demo/device001/telemetry` |
| QoS | 1 |
| Retain | 0 |

The telemetry payload currently uses a simple text format containing temperature, voltage, and device status.

### Configuration Required

The APN is currently a placeholder:

```c
#define SIM800_APN "YOUR_APN"
```

It must be replaced with the correct APN provided by the mobile network operator before testing with a real SIM card.

SIM800 MQTT command support and response behavior may vary depending on the module firmware. The exact module model and firmware must be verified before hardware deployment.

## 5. Software Structure

| File / Directory | Responsibility |
|---|---|
| `Core/Inc/modbus.h` | Modbus module interface |
| `Core/Src/modbus.c` | CRC16, request generation and response parsing |
| `Core/Inc/sim800.h` | SIM800 module interface |
| `Core/Src/sim800.c` | SIM800 AT command handling |
| `Core/Src/main.c` | Initialization, Modbus polling and MQTT publishing |
| `tests/modbus_slave.py` | Python Modbus TCP slave simulator |
| `tests/modbus_master_test.py` | Python Modbus TCP master test |
| `tests/test_crc.py` | Independent Python CRC test |
| `tests/modbus_mqtt_demo.py` | Experimental Python Modbus-to-MQTT integration (WIP) |
| `STM32_Modbus_MQTT.ioc` | STM32CubeMX project configuration |

## 6. Simulation and Testing

The project includes Python-based tools for protocol testing without physical hardware.

### Modbus TCP Simulation

A Python Modbus TCP slave simulator provides sample Holding Register values.

The Python master test connects to the simulator and reads the registers.

Expected sample values:

```text
Temperature: 25 C
Voltage: 12.0 V
PASS: Modbus communication successful
```

### CRC Test

The independent Python CRC test verifies the expected Modbus CRC and request frame:

```text
01 03 00 00 00 02 C4 0B
```

### Firmware Build

The STM32 firmware has been successfully built using STM32CubeIDE.

**Build success does not imply that UART communication, SIM800 connectivity, or MQTT publishing has been verified on physical hardware.**

## 7. Current Limitations and Safety Notes

- Physical STM32F1 and SIM800 hardware testing has not yet been performed.
- Modbus UART/RTU communication has not been validated using a physical RS-485 device.
- The Python Modbus simulator uses TCP; it does not emulate the STM32 UART/RTU interface.
- The SIM800 APN must be configured for the target mobile operator.
- MQTT AT command compatibility depends on SIM800 firmware.
- The public MQTT broker is intended for demonstration only.
- The current MQTT configuration uses unencrypted TCP on port 1883 and does not configure authentication or TLS.
- A production deployment should use a controlled broker, appropriate authentication, TLS where supported, and robust error recovery.
- The current SIM800 command handling and communication flow are prototype implementations and require further validation.

## 8. Development Environment

- STM32CubeIDE
- STM32CubeMX
- STM32 HAL
- Python 3
- PyModbus 3.8.6
- Paho MQTT 2.1.0 (used by the experimental Python integration)

## 9. Project Status

**Current status: Initial firmware prototype implemented; hardware validation pending.**

Implemented:
- Modbus CRC16 module
- Modbus request generation and response parsing
- STM32 UART Modbus master logic
- SIM800 AT command handling
- SIM card and network status checks
- MQTT connection and telemetry publishing logic
- Python Modbus TCP simulation and tests

Next steps:
- Validate UART Modbus RTU communication with a real slave and RS-485 transceiver.
- Test SIM800 AT commands with the target firmware.
- Verify GPRS and MQTT connectivity using a real SIM card.
- Improve communication error handling and recovery.
- Consider non-blocking UART reception using interrupts or DMA.
- Complete integration and hardware testing.

---

**Project purpose:** Demonstrate an embedded IoT gateway architecture connecting Modbus-based devices to an MQTT infrastructure through a cellular modem.