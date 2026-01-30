from fastapi import APIRouter, Depends
from sqlalchemy.orm import Session

from app.dependencies import get_db
from app.database.models import DeviceData

router = APIRouter(prefix="/state")


@router.get("/{device_id}/state")
def get_current_state(device_id: int, db: Session = Depends(get_db)):
    last = (
        db.query(DeviceData)
        .filter(DeviceData.device_id == device_id)
        .order_by(DeviceData.timestamp.desc())
        .first()
    )

    return {"state": last.state.value if last else "UNKNOWN"}
