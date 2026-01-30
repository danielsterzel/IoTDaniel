import json
from json import JSONDecodeError
from datetime import datetime, timezone

import paho.mqtt.client as mqtt

from app.database.database import SessionLocal
from app.database.models.Device import Device
from app.database.models.DeviceData import DeviceData
from app.database.models.DeviceState import DeviceState

BROKER_IP = "192.168.40.41"
PORT = 1883
TOPIC = "anti_theft/#"

mqtt_client = mqtt.Client()

def on_connect(client, userdata, flags, rc):
    print(f"Connected with result code {rc}")
    client.subscribe(TOPIC)


def on_message(client, userdata, msg):
    print("MQTT RX:", msg.topic, msg.payload)

    parts = [p for p in msg.topic.split("/") if p]

    # anti_theft/<MAC>/<interface>
    if len(parts) != 3:
        return

    _, device_serial, interface = parts

    try:
        payload = json.loads(msg.payload.decode())
    except JSONDecodeError:
        print("Invalid data format")
        return

    if interface not in ("event", "status"):
        return

    db = SessionLocal()

    try:
        device = (
            db.query(Device)
            .filter(Device.serial_number == device_serial)
            .first()
        )

        if not device:
            raise ValueError("No device with this specific MAC address")

        if interface == "status":
            state_enum = DeviceState(payload["state"])
            lat = None
            lon = None
            unix_ts = payload.get("ts")

        elif interface == "event":
            if payload.get("event") != "ALARM":
                return

            state_enum = DeviceState.ALARM
            lat = payload.get("lat")
            lon = payload.get("lon")
            unix_ts = payload.get("ts")

        if unix_ts:
            timestamp = datetime.fromtimestamp(int(unix_ts), tz=timezone.utc)
        else:
            timestamp = datetime.now(tz=timezone.utc)

        data = DeviceData(
            device_id=device.id,
            state=state_enum,
            latitude=lat,
            longitude=lon,
            timestamp=timestamp
        )

        db.add(data)
        db.commit()
        print(f"Updated database for {device_serial}")

    except Exception as e:
        db.rollback()
        print("DB error:", e)

    finally:
        db.close()

def start_mqtt():
    mqtt_client.on_connect = on_connect
    mqtt_client.on_message = on_message

    mqtt_client.connect(BROKER_IP, PORT)
    mqtt_client.loop_start()

