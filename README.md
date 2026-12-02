# ESP32 Wi-Fi Field Kit

A no-extra-hardware project for an ESP32-WROOM-32. The board creates its own
Wi-Fi network and hosts a portable 2.4 GHz Wi-Fi analyzer, along with a device
status dashboard and optional onboard LED control.

## Upload

1. Open `esp32_control_hub/esp32_control_hub.ino` in Arduino IDE.
2. Install/select the **esp32** board platform by Espressif Systems.
3. Select **ESP32 Dev Module** and the serial port for the board, then upload.
4. Open Serial Monitor at **115200 baud** if you want to see the startup details.

## Use

1. Connect a phone or computer to Wi-Fi network **ESP32-Workshop**.
2. Enter password **esp32play**.
3. Open **http://192.168.4.1** in a browser.
4. Tap **Scan Wi-Fi** to list nearby networks by signal strength and see a
   channel-usage chart. Use this to compare signal levels and find less crowded
   channels for your own router. The scan is limited to 2.4 GHz networks and
   may briefly interrupt the ESP32's Wi-Fi connection.
5. The dashboard also displays chip, CPU, uptime, free memory, connected
   devices, and an optional onboard LED control.

The LED pin is set to GPIO 2, which is common on ESP32-WROOM-32 development
boards. If your particular board has no LED on that pin, the dashboard and
status page still work; change `kLedPin` near the top of the sketch to match
your board's LED if needed.

## Linux serial-port access

On Linux, if your user cannot upload to `/dev/ttyUSB0`, add it to the
`dialout` group and sign out and back in:

```sh
sudo usermod -aG dialout "$USER"
```
