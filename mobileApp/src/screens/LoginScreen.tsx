import { useState } from "react";
import { login } from "../api/api";
import styles from "./LoginScreen.module.css";

type Props = {
  onLogin: (userId: number) => void;
};

export default function LoginScreen({ onLogin }: Props) {
  const [email, setEmail] = useState("");
  const [password, setPassword] = useState("");
  const [error, setError] = useState("");

  const handleLogin = async () => {
    try {
      const data = await login(email, password);
      localStorage.setItem("user_id", data.user_id.toString());
      onLogin(data.user_id);
    } catch {
      setError("Invalid credentials");
    }
  };

  return (
    <div className={styles.page}>
      <div className={styles.card}>
        <h2 className={styles.title}>Login</h2>

        <div className={styles.row}>
          <div>
            <div className={styles.label}>Email</div>
            <input
              className={styles.input}
              type="email"
              placeholder="email"
              value={email}
              onChange={(e) => setEmail(e.target.value)}
            />
          </div>

          <div>
            <div className={styles.label}>Password</div>
            <input
              className={styles.input}
              type="password"
              placeholder="password"
              value={password}
              onChange={(e) => setPassword(e.target.value)}
            />
          </div>
        </div>

        <div className={styles.actions}>
          <button className={styles.btn} onClick={handleLogin}>
            Login
          </button>
        </div>

        {error && <div className={styles.error}>{error}</div>}
      </div>
    </div>
  );
}
