from fastapi import APIRouter, Request, Form, Depends, HTTPException
from fastapi.responses import RedirectResponse
from sqlalchemy.orm import Session
from fastapi import Body
import json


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

@router.get("/logout")
def logout(request: Request):
    return request.app.templates.TemplateResponse(
        "home.html",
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

