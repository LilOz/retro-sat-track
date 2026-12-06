# ORBIT satellite and sky tracker

ORBIT tracks artificial satellites, the Sun, Moon, planets and bright stars on an ESP32-S3 with a 480×320 MSP3525/ST7796U display and a push encoder. The board downloads satellite elements directly from CelesTrak over verified HTTPS, synchronizes UTC via NTP, and calculates satellite passes and sky directions locally. After setup, a USB power supply is sufficient.

## Windows setup

Install Python 3.12 or 3.13 for Windows with the Python launcher enabled. In PowerShell, install PlatformIO Core in a virtual environment. The PATH command makes `pio` available in the current window. Run that line again in a new window. [Python for Windows](https://www.python.org/downloads/windows/) · [PlatformIO installation](https://docs.platformio.org/en/stable/core/installation/methods/pypi.html)

```powershell
py -3 -m venv "$env:USERPROFILE\.venvs\platformio"
& "$env:USERPROFILE\.venvs\platformio\Scripts\python.exe" -m pip install platformio==6.2.0
$env:Path = "$env:USERPROFILE\.venvs\platformio\Scripts;$env:Path"
pio --version
```

Use a USB **data** cable in the same ESP32 connector used for the display test. From the repository root, run the following commands. This board appeared as **USB-Enhanced-SERIAL CH343 (COM3)**. Substitute your port from `pio device list` if it differs.

```powershell
cd firmware
pio device list
pio run
pio run -t upload --upload-port COM3
pio device monitor --port COM3
```

If you use the ESP32-S3's native USB connector, Windows lists it as **USB Serial Device**. Select that COM port and add `-e tracker-usb` to the upload and monitor commands. The default `tracker` environment uses the USB-to-UART connector.

If the device is currently attached to WSL, release it with `usbipd detach --busid 1-7` in PowerShell first. Use the BUSID shown by `usbipd list` on your machine. If there is no COM port, check the cable and look for the board under **Ports (COM & LPT)** in Device Manager. For a CH343 with a missing driver, use the bridge manufacturer's driver. [WCH CH343 driver](https://www.wch-ic.com/downloads/CH343SER_EXE.html)

## WSL 2 setup

Install Ubuntu and usbipd-win from an administrator PowerShell window. If Ubuntu is already installed, `wsl --list --verbose` should show version 2. Complete any requested restart and launch Ubuntu to finish its first-run account setup. [Microsoft WSL USB guide](https://learn.microsoft.com/en-us/windows/wsl/connect-usb)

```powershell
wsl --install -d Ubuntu
wsl --update
winget install --interactive --exact dorssel.usbipd-win
```

In Ubuntu, install PlatformIO and give your Linux user serial access. Start a fresh login shell with the new group using `newgrp dialout`. The PATH setting is saved for future Bash sessions.

```bash
sudo apt update
sudo apt install -y python3-venv usbutils
python3 -m venv ~/.venvs/platformio
~/.venvs/platformio/bin/python -m pip install platformio==6.2.0
echo 'export PATH="$HOME/.venvs/platformio/bin:$PATH"' >> ~/.bashrc
export PATH="$HOME/.venvs/platformio/bin:$PATH"
sudo usermod -aG dialout "$USER"
newgrp dialout
```

Leave Ubuntu running. In **administrator PowerShell**, identify the ESP32 and bind it once. The tested CH343 bridge had BUSID `1-7` and VID:PID `1a86:55d3`. Substitute the current BUSID below.

```powershell
usbipd list
usbipd bind --busid 1-7
```

In ordinary PowerShell, attach the shared device. Repeat after unplugging it, restarting WSL, or switching back from Windows. If usbipd reports that its service is stopped, start it with `Start-Service usbipd` in administrator PowerShell.

```powershell
usbipd attach --wsl --busid 1-7
```

In **Ubuntu**, start from the repository root. Use the serial port reported by `pio device list`. The test used `/dev/ttyACM0`. Some bridges appear as `/dev/ttyUSB0`.

```bash
cd firmware
lsusb
pio device list
pio run
pio run -t upload --upload-port /dev/ttyACM0
pio device monitor --port /dev/ttyACM0
```

If upload reports permission denied, check `id -nG` and `ls -l /dev/ttyACM0`. Your current shell needs the owning group, typically `dialout`. If the port is busy, close any other monitor, IDE serial terminal or terminal program using it. If upload stalls at `Connecting`, hold BOOT, tap RESET/EN, and release BOOT when the uploader connects.

## Serial setup and logs

The project configures **115200 baud, 8N1, DTR and RTS low**. Open the monitor, then tap RESET/EN to see startup from the first line. A successful boot reports `MSP3525 480x320 ready`, `VIEW, SELECT and ORBIT / GROUND inputs ready`, `Catalogue storage and downloader ready`, and the first-frame time. On a new board, the display shows `NO WIFI`.

Type the following into the **serial monitor** and press Enter after each command. Keep local echo off while entering the password. Use a 2.4 GHz network. The observer example is central London at 25 metres above sea level. Substitute your own signed latitude, longitude, and elevation, or skip it for globe-only tracking.

```text
wifi YOUR_SSID|YOUR_PASSWORD
observer 51.5 -0.12 25
status
```

The board saves the Wi-Fi profile, observer and satellite selection across resets. Expect `Wi-Fi connected`, `UTC clock ready`, `CelesTrak stations HTTP 200`, a catalogue count, and `Tracker LIVE`. Type `status` for the current NORAD ID, altitude, speed, number of predicted passes and free heap. Type `help` to list commands. Press **Ctrl+C** to close the PlatformIO monitor before flashing again.

To save timestamped serial output, close the ordinary monitor and reopen it with the following command. Replace `COM3` with the Linux device path in WSL. PlatformIO writes the session under `firmware/logs/` when launched from the firmware directory. [PlatformIO serial monitor](https://docs.platformio.org/en/stable/core/userguide/device/cmd_monitor.html)

```sh
pio device monitor --port COM3 --filter time --filter log2file
```

| Display or log | Meaning |
| --- | --- |
| `NO WIFI` | No connection and the board still needs orbital data or UTC. Enter the Wi-Fi command to configure or change networks. |
| `CLOCK` | Wi-Fi is up and the board is waiting for NTP. Check network access to UDP port 123. |
| `NO DATA` | UTC is ready but the selected catalogue has no usable records yet. Check the CelesTrak HTTP result in the serial log. |
| `LIVE` / `CACHED` | The ESP is propagating stored elements with a running clock. `CACHED` indicates that Wi-Fi has dropped. A cold boot needs UTC synchronization again. |
| `OLD GP` | The element epoch is over seven days from the device clock. Prediction accuracy degrades with age. |
| `SGP4 ERR` | The selected elements cannot produce a valid position at the current time. Choose another object or wait for refreshed elements. |
| `HTTP ERR` | CelesTrak returned an HTTP error. Downloads pause across restarts. Use `status` for the code, investigate it, then enter `resume`. The per-group cooldown still applies. |

## Tracking and controls

The home page shows Earth with its latitude and longitude grid always on. UTC sets the day/night boundary. An amber ring marks the observer, and a pulsing cyan ring marks the satellite. Apogee and perigee show the estimated highest and lowest heights along the instantaneous orbit using the same WGS84 reference as the live altitude. Velocity appears above UTC.

| Control | Action |
| --- | --- |
| **VIEW encoder** | Turn through Globe, Telemetry, and Next Pass. A short press returns to Globe from another page or switches between the three-minute spin and `FOLLOW` on Globe. Follow centres the satellite or uses the saved observer when satellite data is unavailable. Hold on the spinning globe to centre the observer. |
| **SELECT encoder on Globe** | Turn through saved favourites. Press to open the catalogue. Hold for 600 ms to add or remove the current target from your eight favourites. |
| **SELECT encoder in the catalogue** | Turn to browse, press to open a group or choose an object, and hold to go back. The tracker restores the selected object after restart. |
| **SELECT encoder on Next Pass** | Turn to choose a pass. Press to cycle List, Sky Compass, and Elevation. Hold from a chart to enter or leave time preview. Turn in preview to scrub, then press to return to the chart. |
| **ORBIT / GROUND toggle** | ORBIT shows the closed orbital loop with a dim far side. GROUND shows where the satellite passes over the rotating Earth, from half an orbit ago to half an orbit ahead. The trail is dashed behind the satellite and solid ahead. The track is open because Earth turns during the orbit. |
| **POWER toggle** | Opens or closes the shared 5 V supply to the ESP32 and TFT. See the [power wiring guide](hardware/ASSEMBLY.md#power-toggle). |

The serial commands `view next`, `view prev`, `view press`, and `home` mirror VIEW, including its long press. Commands `next`, `prev`, `push`, and `back` mirror SELECT. Use `rotate on` and `rotate off` to set the camera directly, or `path orbit` and `path ground` to override the path display until the physical toggle moves. Use `inputs` to read the toggle and raw encoder levels. `encoder 2` and `encoder 4` set both encoders' transitions per detent for the session.

| Catalogue | What you can track |
| --- | --- |
| **Solar System** | Moon, Sun, Mercury, Venus, Mars, Jupiter, Saturn, Uranus and Neptune |
| **Bright Stars** | Sirius, Polaris, Vega, Arcturus, Capella, Altair, Deneb and Betelgeuse |
| **Satellites** | 20 CelesTrak groups, including Stations, Bright Satellites, Recent Launches, Weather, Earth Resources, GPS, Galileo, GLONASS, BeiDou, Iridium NEXT and CubeSats |

**For a sky object**, set the observer over serial once. Globe shows its local azimuth and elevation, and Telemetry adds right ascension, declination of date, and distance. Elevations are geometric. Sky tracking needs a valid clock and uses the ephemeris built into the firmware. [Astronomy Engine v2.1.19](https://github.com/cosinekitty/astronomy/tree/v2.1.19/source/c) · [ESA Hipparcos star catalogue](https://cdsarc.cds.unistra.fr/viz-bin/cat/I/239)

**For a satellite**, Telemetry shows altitude, speed, local look angles, and orbital parameters. Next Pass shows a countdown and the path above 10° elevation. The sky compass has true north at the top and the zenith at its centre. The elevation chart shows height above the horizon throughout the selected pass.

The board streams the selected group's GP CSV into flash and pages the picker through the complete downloaded group. Stations loads by default. Each group becomes eligible for refresh after six hours. A failed transfer leaves the previous catalogue usable and enforces a two-hour cooldown across reboots. UTC, the selected object's position, a 48-point orbit and geometric passes are all calculated or maintained on the board. The pass list covers up to eight passes over the next 48 hours above 10° elevation. `observer off` clears the saved observer. [CelesTrak GP formats](https://celestrak.org/NORAD/documentation/gp-data-formats.php) · [CelesTrak usage policy](https://celestrak.org/usage-policy.php) · [SGP4 library](https://github.com/sparkfun/SparkFun_SGP4_Arduino_Library)

## Tested wiring

| MSP3525 or control | ESP32-S3 |
| --- | --- |
| SCK / MOSI (SDI) | GPIO 12 / 11 |
| LCD_CS / LCD_RS (D/C) / LCD_RST | GPIO 10 / 9 / 14 |
| MISO (SDO) | Unused by the write-only 12 MHz display bus |
| VIEW encoder A / B / push | GPIO 4 / 5 / 6 |
| SELECT encoder A / B / push | GPIO 16 / 17 / 18 |
| ORBIT / GROUND toggle | GPIO 7, switch to GND |
| POWER toggle | In series with the single 5 V supply, upstream of the ESP32 and TFT |
| Display VCC / GND | USB-derived 5 V rail / common GND on the tested module |

The encoder commons, encoder push returns, and ORBIT / GROUND return go to ground. The firmware enables internal pull-ups and selects GROUND when the switch is closed. [Assembly](hardware/ASSEMBLY.md) · [Enclosure and print files](hardware/cad/enclosure/)

## Development checks

Run the firmware build once to install the pinned libraries. From the **repository root**, use CMake and a C++17 host compiler for the orbital reference check. On Ubuntu, `sudo apt install build-essential cmake` installs those tools.

```sh
pio run -d firmware
cmake -S firmware/tests -B build/check
cmake --build build/check
ctest --test-dir build/check --output-on-failure
```

For the optional sample-data UI preview on Linux or WSLg, install `libx11-dev`, run `cmake -S firmware/preview -B build/preview`, then `cmake --build build/preview` and `./build/preview/orbit-preview`. Left and Right change pages, Up and Down browse, Enter selects, Escape simulates holding SELECT, and Home simulates pressing VIEW. Use R to switch the camera and T to switch the path display.

## Map data

The globe uses public-domain Natural Earth 1:110m land rings, packed into centidegrees in the firmware. [Natural Earth dataset](https://github.com/nvkelso/natural-earth-vector/blob/master/geojson/ne_110m_land.geojson) · [Public-domain terms](https://www.naturalearthdata.com/about/terms-of-use/)
