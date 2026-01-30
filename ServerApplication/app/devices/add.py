from fastapi import APIRouter, Request, Form, Depends
from fastapi.responses import RedirectResponse
from sqlalchemy.orm import Session

from app.database.models.Device import Device
from app.dependencies import get_db

router = APIRouter(prefix="/devices")


@router.post("/add")
def add_device(
    request: Request,
    serial_number: str = Form(...),
    db: Session = Depends(get_db)
):
    user_id = request.session.get("user_id")
    if not user_id:
        return RedirectResponse("/login", status_code=302)

    device = db.query(Device).filter(
        Device.serial_number == serial_number
    ).first()

    if device:
        device.owner_id = user_id
    else:
        device = Device(
            serial_number=serial_number,
            owner_id=user_id
        )
        db.add(device)

    db.commit()
    return RedirectResponse("/dashboard", status_code=302)
