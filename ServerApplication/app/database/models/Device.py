from sqlalchemy import Column, Integer, String, ForeignKey, DateTime
from app.database.database import Base
from sqlalchemy.orm import relationship


class Device(Base):
    __tablename__ = "device"
    id = Column(Integer, primary_key=True)
    serial_number = Column(String, unique=True, index=True)
    owner_id = Column(Integer, ForeignKey('users.id'))
    claimed_at = Column(DateTime)

    data = relationship("DeviceData", backref="device", cascade="all, delete-orphan")

