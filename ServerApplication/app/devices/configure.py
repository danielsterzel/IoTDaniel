from fastapi import APIRouter, Request, Depends, HTTPException, Form, Body
from fastapi.responses import RedirectResponse
from sqlalchemy.orm import Session
import json

from app.database.models.Device import Device
from app.database.models.DeviceData import DeviceData
from app.dependencies import get_db
from app.core.mqtt_client import mqtt_client

router = APIRouter()

@router.get("/devices/{device_id}")
def device_view(
    device_id: int,
    request: Request,
    db: Session = Depends(get_db),
):
    user_id = request.session.get("user_id")

    device = (
        db.query(Device)
        .filter(
            Device.id == device_id,
            Device.owner_id == user_id
        )
        .first()
    )

    if not device:
        raise HTTPException(status_code=404)

    last_location = (
        db.query(DeviceData)
        .filter(
            DeviceData.device_id == device.id,
            DeviceData.latitude.isnot(None),
            DeviceData.longitude.isnot(None),
        )
        .order_by(DeviceData.timestamp.desc())
        .first()
    )
    last_status = (
        db.query(DeviceData)
        .filter(DeviceData.device_id == device.id)
        .order_by(DeviceData.timestamp.desc())
        .first()
    )

    return request.app.templates.TemplateResponse(
        "device.html",
        {
            "request": request,
            "device": device,
            "location": last_location,
            "status": last_status
        }
    )

@router.post("/devices/{device_id}/command")
def send_command(
    device_id: int,
    cmd: str = Form(...),
    request: Request = None,
    db: Session = Depends(get_db),
):
    user_id = request.session.get("user_id")

    device = (
        db.query(Device)
        .filter(
            Device.id == device_id,
            Device.owner_id == user_id
        )
        .first()
    )

    if not device:
        raise HTTPException(status_code=404)

    topic = f"anti_theft//{device.serial_number}/command"
    mqtt_client.publish(topic, cmd)

    return RedirectResponse(
        f"/devices/{device.id}",
        status_code=302
    )

@router.get("/devices/{device_id}/status")
def device_status(
    device_id: int,
    request: Request,
    db: Session = Depends(get_db),
):
    user_id = request.session.get("user_id")

    device = (
        db.query(Device)
        .filter(
            Device.id == device_id,
            Device.owner_id == user_id
        )
        .first()
    )

    if not device:
        raise HTTPException(status_code=404)

    last_state = (
        db.query(DeviceData)
        .filter(DeviceData.device_id == device.id)
        .order_by(DeviceData.timestamp.desc())
        .first()
    )

    if not last_state:
        return {"state": "UNKNOWN"}

    return {
        "state": last_state.state.value,
        "timestamp": last_state.timestamp.isoformat(),
    }

@router.get("/devices/{device_id}/configure")
def device_config(device_id : int, request: Request, db: Session = Depends(get_db)):
    user_id = request.session.get("user_id")
    device = (
        db.query(Device).filter(Device.id == device_id, Device.owner_id == user_id).first()
    )
    if not device:
        raise HTTPException(status_code=404)
    return request.app.templates.TemplateResponse(
        "configure.html",
        {
            "request": request,
            "device": device
        }
    )

@router.post("/devices/{device_id}/mpu/config")
def configure_mpu(
    device_id: int,
    request: Request,
    payload: dict = Body(...),
    db: Session = Depends(get_db),
):
    user_id = request.session.get("user_id")

    device = (
        db.query(Device)
        .filter(
            Device.id == device_id,
            Device.owner_id == user_id
        )
        .first()
    )

    if not device:
        raise HTTPException(status_code=404)

    topic = f"anti_theft//{device.serial_number}/sensor/mpu/config"

    mqtt_client.publish(topic, json.dumps(payload))

    return {"ok": True}
