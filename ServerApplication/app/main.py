import threading

from contextlib import asynccontextmanager
from fastapi import FastAPI
from starlette.middleware.sessions import SessionMiddleware
from fastapi.staticfiles import StaticFiles
from fastapi.templating import Jinja2Templates
from fastapi.middleware.cors import CORSMiddleware

from app.database.database import engine, Base
from app.auth import router as auth_router
from app.core.mqtt_client import start_mqtt
from app.devices.getState import router as state_router
from app.devices.add import router as add_devices_router
from app.devices.configure import router as devices_router
from app.devices.api import router as devices_api

@asynccontextmanager
async def lifespan(app: FastAPI):
    threading.Thread(target=start_mqtt, daemon=True).start()
    yield

app = FastAPI(lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["http://localhost:5173"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(auth_router)
app.include_router(add_devices_router)
app.include_router(devices_router)
app.include_router(state_router)
app.include_router(devices_api)


app.add_middleware(SessionMiddleware, secret_key="secret")
app.mount("/static", StaticFiles(directory="app/static"), name="static")

templates = Jinja2Templates(directory="app/templates")
app.templates = templates

Base.metadata.create_all(bind=engine)
