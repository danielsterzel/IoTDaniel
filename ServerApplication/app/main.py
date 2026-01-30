import threading
from contextlib import asynccontextmanager

from fastapi import FastAPI
from starlette.middleware.sessions import SessionMiddleware
from fastapi.staticfiles import StaticFiles
from fastapi.templating import Jinja2Templates

from app.database.database import engine, Base
from app.auth import router as auth_router
from app.core.mqtt_client import start_mqtt
from app.devices.getState import router as state_router
from app.devices.add import router as devices_router

@asynccontextmanager
async def lifespan(app: FastAPI):
    threading.Thread(target=start_mqtt, daemon=True).start()
    yield

app = FastAPI(lifespan=lifespan)

app.include_router(auth_router)
app.include_router(devices_router)
app.include_router(state_router)


app.add_middleware(SessionMiddleware, secret_key="secret")
app.mount("/static", StaticFiles(directory="app/static"), name="static")

templates = Jinja2Templates(directory="app/templates")
app.templates = templates

Base.metadata.create_all(bind=engine)
