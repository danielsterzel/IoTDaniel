from sqlalchemy import Column, Integer, ForeignKey, Float, Enum, DateTime
from app.database.database import Base
from app.database.models.DeviceState import DeviceState


class DeviceData(Base):
    __tablename__ = "device_data"
    id = Column(Integer, primary_key=True, index=True)
    device_id = Column(Integer, ForeignKey('device.id'), index=True, nullable=False)

    state = Column(Enum(DeviceState), nullable=False)
    latitude = Column(Float, nullable=True)
    longitude = Column(Float, nullable=True)
    timestamp = Column(DateTime, index=True)

