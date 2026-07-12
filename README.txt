## AI Project Summary

### Architecture

The system consists of **three components**:

1. **ESP32 (Sensor Node)**

   * Reads tank probe GPIOs using `INPUT_PULLUP`.
   * Converts the probe states into a comma-separated `0/1` string.
   * Sends the data every second to:

     ```
     http://192.168.10.222/update-distance?value=...
     ```
   * **0 = Water detected (Wet)**
   * **1 = No water (Dry)**

2. **Arduino Ethernet Web Server**

   * Runs at **192.168.10.222**.
   * Hosts the dashboard from the SD card.
   * Provides two API endpoints:

     * `GET /update-distance` → Receives and stores the latest sensor data.
     * `GET /tank-level` → Returns the latest tank data as JSON.

3. **Web Dashboard**

   * Polls `/tank-level` every second.
   * Displays:

     * Tank water level
     * Wet/Dry status of each probe
     * ESP32 connection status

### Current Issues

* Three duplicate dashboard files exist:

  * `INDEX.HTML`
  * `INDEX.HTM`
  * `INDE.HTML`
* **Pin mismatch:**

  * ESP32 sends **19 GPIO values**.
  * Dashboard expects **20 values** (includes GPIO 0 which was removed later due to resetting functionality and AI didn't checked this).
* Wi-Fi SSID and password are hardcoded in the ESP32 firmware.
* `/update-distance` is a legacy endpoint name; it now transfers **tank sensor states**, not distance.
* Arduino uses basic HTTP request parsing, suitable for simple embedded applications but not scalable.

### Overall Workflow

```
Tank Probes
      ↓
ESP32
(Read GPIOs)
      ↓
Wi-Fi
      ↓
Arduino Ethernet Server
(Store latest readings)
      ↓
REST API (/tank-level)
      ↓
Web Dashboard
(Display live tank level & probe status)
```
