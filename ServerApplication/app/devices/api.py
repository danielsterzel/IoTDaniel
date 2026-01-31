import json

from datetime import datetime

from fastapi import APIRouter, Depends, HTTPException, Body
from sqlalchemy.orm import Session

from app.database.models.Device import Device
from app.database.models.DeviceData import DeviceData
from app.database.models.User import User
from app.dependencies import get_db
from app.core.mqtt_client import mqtt_client
from app.core.security import verify_password
from sqlalchemy.sql.functions import user

router = APIRouter(prefix="/api")

@router.post("/login")
def login(email: str = Body(...),
          password: str = Body(...),
          db: Session = Depends(get_db)):

    user = db.query(User).filter(User.email == email).first()

    if not user or not verify_password(password, user.password):
        raise HTTPException(status_code=400, detail="Incorrect email or password")
    return {"user_id": user.id}

@router.get("/devices/{user_id}")
def return_device(user_id: int,
                  db: Session = Depends(get_db)):
    devices = db.query(Device).filter(Device.owner_id == user_id).all()

    return [
        {
            "id": d.id,
            "serial_number": d.serial_number,
            "owner_id": d.owner_id,
            "claimed_at": d.claimed_at.isoformat() if d.claimed_at else None,
        } for d in devices
    ]
@router.post("/devices/{device_id}/command")
def send_command(
        device_id : int,
        command: str = Body(...),
        user_id: int = Body(...),
        db: Session = Depends(get_db)):

    device = db.query(Device).filter(Device.id == device_id,
                                     Device.owner_id == user_id).first()
    if not device:
        raise HTTPException(status_code=404, detail="Device not found")
    topic = f"anti_theft//{device.serial_number}/command"
    mqtt_client.publish(topic, command)

    return {"ok": True}


@router.get("/devices/{device_id}/status")
def device_status(device_id: int, db: Session = Depends(get_db)):
    last_state = (
        db.query(DeviceData)
        .filter(DeviceData.device_id == device_id)
        .order_by(DeviceData.timestamp.desc())
        .first()
    )

    last_location = (
        db.query(DeviceData)
        .filter(
            DeviceData.device_id == device_id,
            DeviceData.latitude.isnot(None),
            DeviceData.longitude.isnot(None),
        )
        .order_by(DeviceData.timestamp.desc())
        .first()
    )

    return {
        "state": last_state.state if last_state else "UNKNOWN",
        "lat": last_location.latitude if last_location else None,
        "lon": last_location.longitude if last_location else None,
        "timestamp": last_state.timestamp.isoformat() if last_state else None,
    }


@router.post("/devices/claim")
def claim_device(user_id: int = Body(...),
                 serial_number:str = Body(...),
                 db: Session = Depends(get_db)):
    device = db.query(Device).filter(Device.serial_number == serial_number).first()
    if not device:
        device = Device(serial_number=serial_number, owner_id=user_id, claimed_at=datetime.now())
        db.add(device)
    else:
        device.owner_id = user_id
    db.commit()
    return {"ok": True}

@router.post("/devices/{device_id}/mpu/config")
def configure_mpu_mobile(
        device_id: int,
        user_id: int = Body(...),
        payload: dict = Body(...),
        db: Session = Depends(get_db)):

    device = (db.query(Device).filter(Device.id == device_id, Device.owner_id == user_id).first())

    if not device:
        raise HTTPException(status_code=404, detail="Device not found")

    topic = f"anti_theft//{device.serial_number}/sensor/mpu/config"
    mqtt_client.publish(topic, json.dumps(payload))
    return {"ok": True}