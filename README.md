# 🔐 FingerNode  
**AS608 Fingerprint Web Manager for ESP8266**

FingerNode is a lightweight **web-based fingerprint management system** for the **AS608 / ZFM fingerprint sensors**, powered by **ESP8266 (NodeMCU)**.  
It lets you enroll, identify, view, and delete fingerprint templates — all directly from a **web browser**, with **no external software required**.

> 🧠 Designed by [Shahin].

---

## 📸 Overview

```
      +-------------------------+
      |     Web Browser (UI)    |
      |   Enroll / Identify /   |
      |   List / Delete IDs     |
      +------------▲------------+
                   │  HTTP / JSON
                   │
         +---------▼---------+
         |  NodeMCU ESP8266  |
         |  Web Server + WiFi|
         +---------▲---------+
                   │ UART
                   │
         +---------▼---------+
         |  AS608 Fingerprint |
         |      Sensor        |
         +--------------------+
```

FingerNode provides a **clean Persian–English bilingual web interface**, showing live sensor & Wi-Fi status, allowing user operations like enroll, identify, list, and delete fingerprints.

---

## ✨ Features

- 🖐️ **Enroll / Identify fingerprints** directly from browser  
- 📡 **Automatic Wi-Fi connection** or fallback Access Point mode  
- 🧱 **List & delete stored templates** easily (no image data)  
- 🌐 Built-in **HTTP web server** (no need for external server)  
- 🧾 **Persian error messages** for local use & testing  
- ⚡ Works standalone — just power and connect via Wi-Fi  

---

## 🧩 Hardware Requirements

| Component | Description |
|------------|--------------|
| **ESP8266 NodeMCU** | Main controller & web server |
| **AS608 / ZFM60 / ZFM20** | UART-based fingerprint sensor |
| **Power** | 5V (with proper current supply) |
| **Connections** | RX ↔ TX, TX ↔ RX, GND ↔ GND, VCC ↔ 5V |

> ⚠️ Make sure GND is common between the sensor and NodeMCU.  
> Recommended baud rate: **57600** (adjust in code if needed).

---

## ⚙️ Setup & Configuration

1. Open the `.ino` or `.cpp` file in **Arduino IDE**.  
2. Install required libraries:
   - `ESP8266WiFi`
   - `ESP8266WebServer`
   - `Adafruit_Fingerprint`
3. Enter your Wi-Fi credentials at the top of the file:
   ```cpp
   const char* ssid     = "YourWiFiName";
   const char* password = "YourWiFiPassword";
   ```
4. Upload the code to NodeMCU.  
5. Open Serial Monitor at **115200 baud** to see logs.

📝 Note: If you share RX and TX pins with the fingerprint sensor, the serial logs will not work.

If Wi-Fi connection fails within 20 seconds, FingerNode will start in **Access Point mode** with:
```
SSID: FP-NodeMCU
PASSWORD: ChangeMe_1234
IP:   192.168.4.1
```

---

## 🌍 Accessing the Web Panel

1. Connect your computer or phone to the same Wi-Fi network (or to FP-NodeMCU).  
2. Open your browser and go to:

```
http://<device_ip>/
```
or  
```
http://192.168.4.1/
```


📝 If you can't find the device IP, use an IP scanner (for example: Fing on mobile, Advanced IP Scanner on Windows, or Angry IP Scanner) to discover the device on your network.


3. You’ll see the management dashboard.

---

## 🧭 Web Interface Sections

### 🧱 Status Card
- Shows Wi-Fi connection status, IP address, and mode (STA / AP)
- Shows sensor readiness and number of stored templates

### 🖐️ Fingerprint Actions
- **Enroll**: Register new fingerprint with chosen ID  
- **Identify**: Detect an existing fingerprint  
- **List / Navigate IDs**: View all registered template IDs  
- **Delete**: Remove selected fingerprint template  

### 🧾 Log Console
- Real-time log output of all operations (in Persian)
- Clear button to reset log window

---

## 🧠 API Endpoints

| Endpoint | Method | Description |
|-----------|---------|-------------|
| `/` | GET | Web UI |
| `/status` | GET | Returns JSON with Wi-Fi & sensor state |
| `/enroll?id=<ID>` | GET | Start fingerprint enrollment |
| `/identify` | GET | Run identification process |
| `/tpl/list` | GET | List stored template IDs |
| `/tpl/delete?id=<ID>` | GET | Delete a template by ID |

### Example Response
```json
{
  "wifiReady": true,
  "sensorOK": true,
  "templates": 5,
  "ip": "192.168.4.1"
}
```

---

## 🧾 Configuration Constants

| Name | Default | Description |
|------|----------|-------------|
| `MIN_ID` | 0 | Minimum ID allowed |
| `MAX_ID` | 127 | Maximum ID (sensor dependent) |
| `Serial Baud` | 57600 | Communication baud rate |
| `Wi-Fi Timeout` | 20s | Time before switching to AP mode |

---

## 🧪 Testing Workflow

1. Power up the board — check Serial Monitor for `[FP] Verified`.  
2. Access the web UI and check that status turns “Connected” and “Sensor Ready”.  
3. Enter a new ID and press **Enroll**. Follow instructions to scan the same finger twice.  
4. After success, ID count increases by +1.  
5. Try **Identify** — the matched ID and confidence value will appear.  
6. Select that ID and press **Delete** to remove it.  
7. Confirm that Identify now fails for that finger.

---

## ⚠️ Notes & Recommendations

- Ensure **RX/TX are correctly wired** (crossed).  
- If communication fails, try changing baud rate to 19200.  
- Use **short wires** and stable 5V power to avoid noise errors.  
- Passwords in source code should be replaced with secure credentials before release.  
- For better security, add password protection to the AP mode:
  ```cpp
  WiFi.softAP("FP-NodeMCU", "ChangeMe_1234");
  ```

---

## 🧱 Project Structure

```
FingerNode/
│
├── src/
│   └── main.ino           # Core firmware (ESP8266 + AS608 logic)
│
├── README.md              # This documentation
└── LICENSE                # License (MIT)
```

---

## 📦 Future Improvements

- 🔁 Batch delete (range-based clearing)  
- 🧮 Export / backup fingerprint data  
- 🔒 Admin authentication for web UI  
- ⚙️ ESP32 compatibility version  
- 🌐 English / Persian language toggle  

---

## 🧑‍💻 Author

**Developed by [Shahin]**  
📧 Contact: info@shahindev.com

---

## 🪪 License

**MIT License**  

You’re free to use, modify, and distribute this code for personal or commercial purposes.  
Please retain the original project name **FingerNode** and author credit in documentation.

---

## 🌟 Acknowledgments

- [Adafruit Fingerprint Library](https://github.com/adafruit/Adafruit-Fingerprint-Sensor-Library)
- [ESP8266 Arduino Core](https://github.com/esp8266/Arduino)
- The open-source community for amazing embedded tools ❤️

---

## 🏁 Summary

FingerNode is a **minimal yet complete** web-based fingerprint management system built for makers, IoT developers, and embedded engineers who want full control over AS608 sensors — **without PC software, just a browser**.

---

**⭐ Star this repository** if you found it useful,  
and feel free to fork and improve it!
