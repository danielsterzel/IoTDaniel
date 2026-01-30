from fastapi import APIRouter, Request, Form, Depends, HTTPException
from fastapi.responses import RedirectResponse
from sqlalchemy.orm import Session

from app.database.models.User import User
from app.database.models.Device import Device
from app.database.models.DeviceData import DeviceData
from app.dependencies import get_db
from app.core.security import hash_password, verify_password
from app.core.mqtt_client import mqtt_client
router = APIRouter()


@router.get("/")
def home(request: Request):
    return request.app.templates.TemplateResponse(
        "home.html",
        {"request": request}
    )

@router.get("/register")
def register_form(request: Request):
    return request.app.templates.TemplateResponse(
        "register.html",
        {"request": request}
    )


@router.post("/register")
def register(
    email: str = Form(...),
    password: str = Form(...),
    db: Session = Depends(get_db)
):
    user = User(
        email=email,
        password=hash_password(password)
    )
    db.add(user)
    db.commit()
    return RedirectResponse("/login", status_code=302)


@router.get("/login")
def login_form(request: Request):
    return request.app.templates.TemplateResponse(
        "login.html",
        {"request": request}
    )


@router.post("/login")
def login(
    request: Request,
    email: str = Form(...),
    password: str = Form(...),
    db: Session = Depends(get_db)
):
    user = db.query(User).filter(User.email == email).first()

    if not user or not verify_password(password, user.password):
        return {"error": "Invalid credentials"}

    request.session["user_id"] = user.id
    return RedirectResponse("/dashboard", status_code=302)


@router.get("/dashboard")
def dashboard(request: Request, db: Session = Depends(get_db)):
    user_id = request.session.get('user_id')

    if not user_id:
        return RedirectResponse("/login", status_code=302)

    devices = db.query(Device).filter(Device.owner_id == user_id).all()
    return request.app.templates.TemplateResponse(
        "dashboard.html",
        {"request": request,
         "devices":devices}
    )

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
