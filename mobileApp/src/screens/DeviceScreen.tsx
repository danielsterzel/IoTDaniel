import { useEffect, useState } from "react";
import { getDeviceState } from "../api/api";
import { MapContainer, TileLayer, Marker } from "react-leaflet";
import ConfigurationScreen from "./ConfigurationScreen";
import "leaflet/dist/leaflet.css";
import styles from "./DeviceScreen.module.css";

const Map = MapContainer as any;

type Props = {
  device: any;
  userId: number;
  onBack: () => void;
};

export default function DeviceScreen({ device, userId, onBack }: Props) {
  const [status, setStatus] = useState<any | null>(null);
  const [showConfig, setShowConfig] = useState(false);

  const loadStatus = async () => {
    const data = await getDeviceState(device.id);
    setStatus(data);
  };

  useEffect(() => {
    loadStatus();
  }, []);

  if (showConfig) {
    return (
      <ConfigurationScreen
        device={device}
        userId={userId}
        onBack={() => setShowConfig(false)}
      />
    );
  }

  return (
    <div className={styles.page}>
      <div className={styles.card}>
        <div className={styles.titleRow}>
          <h2 className={styles.title}>Device {device.serial_number}</h2>
          <div className={styles.badge}>{status?.state ?? "UNKNOWN"}</div>
        </div>

        <div className={styles.grid}>
          <div className={styles.kv}>
            <div className={styles.k}>Latitude</div>
            <div className={styles.v}>{status?.lat ?? "-"}</div>
          </div>
          <div className={styles.kv}>
            <div className={styles.k}>Longitude</div>
            <div className={styles.v}>{status?.lon ?? "-"}</div>
          </div>
        </div>

        {status?.lat && status?.lon && (
          <div className={styles.mapWrap}>
            <Map
              center={[status.lat, status.lon]}
              zoom={15}
              style={{ height: 300, width: "100%" }}
            >
              <TileLayer url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png" />
              <Marker position={[status.lat, status.lon]} />
            </Map>
          </div>
        )}

        <div className={styles.actions}>
          <button
            className={`${styles.btn} ${styles.btnPrimary}`}
            onClick={loadStatus}
          >
            Refresh
          </button>
          <button
            className={styles.btn}
            onClick={() => setShowConfig(true)}
          >
            Configure
          </button>
          <button className={styles.btn} onClick={onBack}>
            Back
          </button>
        </div>
      </div>
    </div>
  );
}
