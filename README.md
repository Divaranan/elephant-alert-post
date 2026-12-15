# Elephant Alert Post

AI early-warning post for villages (Quantum+ IoT Kit, project 03).
A PIR sensor feels movement, a tablet camera takes a photo, Gemini AI decides **elephant / person / nothing**,
and the ESP32 flashes red lights and sounds a siren when an elephant is seen.

## Files

| File | What it is |
|---|---|
| `index.html` | AI page for the tablet (camera + Gemini + Bluetooth/USB). No training needed. |
| `teachable.html` | Optional AI page that uses your own Teachable Machine model instead of Gemini. |
| `arduino/03_elephant_alert/03_elephant_alert.ino` | ESP32 code. |
| `guides/Elephant_Alert_Kids_Guide.pdf` | Colourful build guide for students. |
| `guides/Elephant_Alert_Student_Guide.pdf` | Simple build guide. |

## Live page

After GitHub Pages is on, the AI page is at:

```
https://YOUR-USERNAME.github.io/elephant-alert-post/
```

Open it in **Chrome on an Android tablet** (camera + Bluetooth need https).

## Wiring

| Part | Pin | ESP32 |
|---|---|---|
| PIR | VCC / OUT / GND | VIN / D33 / GND |
| LED strip | red / green / white | VIN / D5 / GND |
| Buzzer | + / - | D23 / D22 |

## Arduino setup

- Board package: **esp32 by Espressif Systems 3.3.x**, board **ESP32 Dev Module**
- Library: **Adafruit NeoPixel**
- Do **not** install the old "ESP32 BLE Arduino" library
- Change `LEDS = 12` to the number of LEDs on your strip

## Messages

| Letter | Direction | Meaning |
|---|---|---|
| M | ESP32 to tablet | PIR felt movement |
| E | tablet to ESP32 | Elephant: red flash + siren 15 s |
| P | tablet to ESP32 | Person: amber blink |
| C | tablet to ESP32 | Clear / stop alarm |

Your Gemini API key is typed into the page on the tablet and saved only on that device. Never put the key inside these files.
