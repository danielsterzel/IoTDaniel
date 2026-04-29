import { useEffect, useState } from "react";
import { getDevices, sendCommand, claimDevice } from "../api/api";
import DeviceScreen from "./DeviceScreen";
import styles from "./DevicesScreen.module.css";

type Props = {
  userId: number;
  onLogout: () => void;
};

export default function DevicesScreen({ userId, onLogout }: Props) {
  const [devices, setDevices] = useState<any[]>([]);
  const [serial, setSerial] = useState("");
  const [selectedDevice, setSelectedDevice] = useState<any | null>(null);

  const loadDevices = async () => {
    const data = await getDevices(userId);
    setDevices(Array.isArray(data) ? data : []);
  };

  const handleClaim = async () => {
    await claimDevice(userId, serial);
    setSerial("");
    await loadDevices();
  };

  useEffect(() => {
    loadDevices();
  }, [userId]);

  if (selectedDevice) {
    return (
      <DeviceScreen
        device={selectedDevice}
        userId={userId}
        onBack={() => setSelectedDevice(null)}
      />
    );
  }

  return (
    <div className={styles.page}>
      <div className={styles.header}>
        <div>
          <h2 className={styles.title}>My devices</h2>
          <div className={styles.subtitle}>Pair, control and open devices</div>
        </div>
      </div>

      <div className={styles.card}>
        <div className={styles.pairRow}>
          <input
            className={styles.input}
            placeholder="device serial"
            value={serial}
            onChange={(e) => setSerial(e.target.value)}
          />
          <button className={styles.btn} onClick={handleClaim}>
            Pair device
          </button>
        </div>

        {devices.length === 0 ? (
          <div className={styles.empty}>No devices paired</div>
        ) : (
          <ul className={styles.list}>
            {devices.map((d) => (
              <li key={d.id} className={styles.item}>
                <div className={styles.itemTop}>
                  <div className={styles.serial}>{d.serial_number}</div>
                </div>

                <div className={styles.actions}>
                  <button
                    className={styles.btnSmall}
                    onClick={() => sendCommand(d.id, userId, "ARM")}
                  >
                    ARM
                  </button>

                  <button
                    className={`${styles.btnSmall} ${styles.btnDanger}`}
                    onClick={() => sendCommand(d.id, userId, "DISARM")}
                  >
                    DISARM
                  </button>

                  <button
                    className={styles.btnSmall}
                    onClick={() => setSelectedDevice(d)}
                  >
                    Open
                  </button>
                </div>
              </li>
            ))}
          </ul>
        )}
        <button className={styles.btnSmall} onClick={onLogout}>
          Logout
        </button>
      </div>
    </div>
  );
}
