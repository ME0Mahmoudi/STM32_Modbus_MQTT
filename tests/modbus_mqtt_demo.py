
"""
WIP: Python Modbus TCP to MQTT integration experiment.

Purpose:
    Read telemetry data from the simulated Modbus TCP slave
    and publish it to an MQTT broker.

Current status:
    Modbus TCP read has been tested successfully.
    MQTT publishing has not yet been verified successfully.
    A publish timeout was observed with the public test broker.

Note:
    This is an experimental integration test, not the final
    STM32/SIM800 MQTT implementation.
"""

import json
import time

import paho.mqtt.client as mqtt
from pymodbus.client import ModbusTcpClient

# Modbus configuration
MODBUS_HOST = "127.0.0.1"
MODBUS_PORT = 5020

# MQTT configuration
MQTT_HOST = "test.mosquitto.org"
MQTT_PORT = 1883
MQTT_TOPIC = "interview-demo/device001/telemetry"


def read_modbus_data():
    client = ModbusTcpClient(
        MODBUS_HOST,
        port=MODBUS_PORT,
        timeout=3
    )

    try:
        if not client.connect():
            raise ConnectionError("Modbus connection failed")

        result = client.read_holding_registers(
            address=0,
            count=2,
            slave=1
        )

        if result.isError():
            raise RuntimeError(f"Modbus read error: {result}")

        return {
            "temperature": result.registers[0],
            "voltage": result.registers[1] / 10.0,
            "status": 1
        }

    finally:
        client.close()


def publish_mqtt(data):
    client = mqtt.Client(
        callback_api_version=mqtt.CallbackAPIVersion.VERSION2
    )

    try:
        client.connect(MQTT_HOST, MQTT_PORT, 60)
        client.loop_start()

        payload = json.dumps(data)

        result = client.publish(
            MQTT_TOPIC,
            payload,
            qos=1
        )

        result.wait_for_publish(timeout=10)

        if not result.is_published():
            raise RuntimeError("MQTT publish timeout")

        print("MQTT published successfully")
        print("Topic:", MQTT_TOPIC)
        print("Payload:", payload)

    finally:
        client.disconnect()
        client.loop_stop()


if __name__ == "__main__":
    print("Reading Modbus registers...")

    telemetry = read_modbus_data()

    print("Received data:", telemetry)

    print("Publishing MQTT message...")
    publish_mqtt(telemetry)

    print("Demo completed")
