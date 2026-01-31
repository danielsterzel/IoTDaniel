import { useState } from "react";
import LoginScreen from "./screens/LoginScreen";
import DevicesScreen from "./screens/DevicesScreen";

function App() {
  const [userId, setUserId] = useState<number | null>(
    Number(localStorage.getItem("user_id")) || null
  );

  const handleLogout = () => {
    localStorage.removeItem("user_id");
    setUserId(null);
  };

  if (!userId) {
    return <LoginScreen onLogin={setUserId} />;
  }

  return <DevicesScreen userId={userId} onLogout={handleLogout} />;
}

export default App;
