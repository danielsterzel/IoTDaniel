const API = "http://127.0.0.1:8000"

export async function login(email: string, password: string)
{
    const res = await fetch(`${API}/api/login`, 
        {
            method: "POST",
            headers: {"Content-type" : "application/json"},
            body: JSON.stringify({email, password})
        });

        if(!res.ok) throw new Error("Login failed");

        return res.json();
}
export async function getDevices(userId: number)
{
    const res = await fetch(`${API}/api/devices/${userId}`);
    return res.json();
}

export async function sendCommand(deviceId: number, userId: number, cmd: string)
{
    await fetch(`${API}/api/devices/${deviceId}/command`, 
        {
            method: "POST",
            headers: {"Content-type" : "application/json"},
            body: JSON.stringify({
                user_id: userId,
                command: cmd
            })
        });
}

export async function claimDevice(userId: number,serialNumber: string)
{
    await fetch(`${API}/api/devices/claim`, 
        {
            method: "POST",
            headers: {"Content-type" : "application/json"},
            body: JSON.stringify
            (
                {
                    user_id: userId,
                    serial_number: serialNumber
                }
            )
        });
}
export async function getDeviceState(deviceId: number)
{
    const res = await fetch(`${API}/api/devices/${deviceId}/status`);
    return res.json();
}

export async function sendMpuConfig(
    deviceId: number,
    userId: number,
    config: any
)
{
    await fetch(`${API}/api/devices/${deviceId}/mpu/config`, 
        {
            method: "POST",
            headers: {"Content-type" : "application/json"},
            body: JSON.stringify({
                user_id: userId,
                payload: config
            })
        });
}