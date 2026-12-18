# IntelliGuard: ESP32 Gas Leak Alert with Phone Call

An ESP32 reads an MQ-2 gas sensor and, when the gas level rises above clean air, lights an LED and places a phone call through the Twilio Voice API.

## How it works
1. The ESP32 connects to Wi-Fi and warms up the sensor for 2 minutes.
2. It measures a clean-air baseline.
3. It reads the sensor every second. If the reading stays at least `RISE` (default 300) above the baseline for 3 readings in a row, the alarm turns on.
4. The ESP32 sends a request to the Twilio Voice API and your phone rings.
5. Calls are limited to one every 5 minutes. Failed calls are retried after 30 seconds.

## Hardware
- ESP32 Dev Module
- MQ-2 gas sensor module
- USB data cable, jumper wires

| MQ-2 pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| AO | GPIO34 |

The MQ-2 works at 3.3 V here but is more sensitive at 5 V. If you power it from 5 V (VIN), put a voltage divider on AO (10 kΩ in series, 20 kΩ to GND) so the ESP32 pin never sees more than 3.3 V.

## Setup
1. Install the Arduino IDE and add **esp32 by Espressif Systems** in Boards Manager.
2. Create a Twilio account, verify your phone number and get a trial phone number.
3. In the Twilio console, create an API key (type Standard). Save the SK key SID and the secret.
4. In the `IntelliGuard` folder, copy `secrets.h.example` to `secrets.h` and fill in your values.
5. Select **ESP32 Dev Module** and your port, then upload.
6. Open Serial Monitor at 115200 baud. Keep the sensor in clean air until `baseline=...` appears.

## Testing
- Hold an unlit lighter near the sensor, outdoors or by a window, and release a short puff of gas.
- When `gas=` rises 300 above the baseline for 3 readings, the LED lights and your phone rings.
- For a quick test, set `WARMUP_MS = 5000` and `RISE = 0`, then restore the normal values.

## Notes
- Twilio trial accounts only allow Twilio's template call message, so the call plays a fixed message. After upgrading, you can send your own spoken text with the `Twiml` parameter.
- Trial accounts can call only verified numbers. Never use emergency numbers (100, 101, 112) as the destination.
- Keys stored in firmware can be extracted from the board. Use an API key (not your Auth Token) and revoke it if the board is lost.
- `client.setInsecure()` skips certificate checking. Use a root certificate for real deployments.
- This is a learning prototype and not a replacement for certified gas detectors.

## Ideas for next steps
Flame sensor, buzzer, custom spoken message, SMS or Telegram alert with a map link, and a server that holds the Twilio keys.
