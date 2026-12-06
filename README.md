# MicroClimate

An always-on room monitor built on an ESP32-C6-Pico and Adafruit BME688 module to log temperature, humidity, and pressure data to an SD card. It hosts a local web-server to remotely view the data.

![alt text](img/dashboard.png)

> [!NOTE]
> Programmed for Windows 11 devices. Support for MacOS and Linux OS not guaranteed.

---

### Compare

Alongside plotting the data, you can compare indoor and outdoor data. The web server asks the viewing device to collect local data from the [Open-Meteo](https://open-meteo.com/) public API.

![alt text](img/compare.png)

---

### Overlays

The dashboard allows you to plot the data with two overlays:

- Day / Night
    - Allows you to view when the sun is up. Useful for correlating increases in temperature with sun exposure.
- PC on time
    - My room always gets hotter and more humid when my computer is running. By running a powershell script `heartbeat.ps1` in the background, your computer sends heartbeats to the microcontroller which lets it know when the computer is running or not. It runs as a background task that can be disabled in " Computer Management > System Tools > Task Scheduler ".

---

### Usage

1. You need to create a file called **`src/password.h`** which stores your local network details so the ESP32 can connect to the WiFi:

```c++
#ifndef PASSWORD_H
#define PASSWORD_H

const char* ssid       = "<WIFI_NAME>";
const char* password   = "<WIFI_PASSWORD>";

#endif
```

2. You can download the code and upload it to an ESP32 (with modifications depending on the type of microcontroller).

3. Place the `./sd/` directory on an SD card and insert it into the SD connector.

4. Visit the dashboard on a device (PC or Laptop) connected to the same local network detailed in Step 1: [http://microclimate.local/](http://microclimate.local/)

5. To setup up the PC on time overlay, you need to run the `install_heartbeat_task.ps1` as Administrator in Windows 11.

> [!NOTE]
> The larger the timeframe requested, the longer it will take for the dashboard to update as there is more data for the microcontroller to process. Expect delays.

> [!IMPORTANT]
> The project uses an mDNS server, so you may not be able to access the site on a mobile phone. Furthermore, you will not be able to access it outside of the local network.

> [!WARNING]
> The project has not been verified to work with multiple devices viewing the page simultaneously. Please refrain from overloading the microcontroller.