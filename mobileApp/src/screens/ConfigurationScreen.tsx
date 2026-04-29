import { useState } from "react";
import { sendMpuConfig } from "../api/api";
import styles from "./ConfigurationScreen.module.css";

type Props = {
  device: any;
  userId: number;
  onBack: () => void;
};

export default function ConfigurationScreen({ device, userId, onBack }: Props) {
  const [accelRange, setAccelRange] = useState("4G");
  const [motionThreshold, setMotionThreshold] = useState(20);
  const [motionDuration, setMotionDuration] = useState(5);
  const [jerkThreshold, setJerkThreshold] = useState(2.5);

  const saveConfig = async () => {
    await sendMpuConfig(device.id, userId, {
      accel_range: accelRange,
      motion_threshold: motionThreshold,
      motion_duration: motionDuration,
      jerk_threshold_g: jerkThreshold,
    });
  };

  return (
    <div className={styles.page}>
      <div className={styles.card}>
        <h2 className={styles.title}>MPU Configuration</h2>

        <div className={styles.field}>
          <div className={styles.label}>Accelerometer range (±G)</div>
          <select
            className={styles.select}
            value={accelRange}
            onChange={(e) => setAccelRange(e.target.value)}
          >
            <option value="2G">±2G</option>
            <option value="4G">±4G</option>
            <option value="8G">±8G</option>
            <option value="16G">±16G</option>
          </select>
        </div>

        <div className={styles.field}>
          <div className={styles.label}>Motion threshold</div>
          <input
            className={styles.input}
            type="number"
            min={1}
            max={255}
            value={motionThreshold}
            onChange={(e) => setMotionThreshold(Number(e.target.value))}
          />
        </div>

        <div className={styles.field}>
          <div className={styles.label}>Motion duration (samples)</div>
          <input
            className={styles.input}
            type="number"
            min={1}
            max={255}
            value={motionDuration}
            onChange={(e) => setMotionDuration(Number(e.target.value))}
          />
        </div>

        <div className={styles.field}>
          <div className={styles.label}>Jerk threshold (g)</div>
          <input
            className={styles.input}
            type="number"
            step={0.1}
            min={0.1}
            max={10}
            value={jerkThreshold}
            onChange={(e) => setJerkThreshold(Number(e.target.value))}
          />
        </div>

        <div className={styles.actions}>
          <button
            className={`${styles.btn} ${styles.btnPrimary}`}
            onClick={saveConfig}
          >
            Apply
          </button>
          <button className={styles.btn} onClick={onBack}>
            Back
          </button>
        </div>
      </div>
    </div>
  );
}
