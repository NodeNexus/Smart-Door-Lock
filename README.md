# RFID door lock

Tap a known card and the latch opens for five seconds. Every scan shows up on a live page.

**[Try it in your browser](https://nodenexus.github.io/Smart-Door-Lock/)**

[![RFID door lock, shown in its browser demo](https://nodenexus.github.io/Smart-Door-Lock/preview.png)](https://nodenexus.github.io/Smart-Door-Lock/)

## What it does

- Opens a servo latch for known cards and closes it again after five seconds.
- Pauses for a minute after five wrong cards in a row.
- Lists the last ten scans with name, time and result.
- Shows the number of an unknown card on the page, ready to copy into the sketch.
- Keeps working without Wi-Fi. The page is only a window on it and cannot open the door.

## Parts

- ESP32 dev board
- MFRC522 card reader and 13.56 MHz cards
- Servo
- Passive buzzer

## Wiring

| Part | Pin | Board |
|---|---|---|
| MFRC522 | SDA (SS) | GPIO21 |
| MFRC522 | RST | GPIO22 |
| MFRC522 | SCK | GPIO18 |
| MFRC522 | MISO | GPIO19 |
| MFRC522 | MOSI | GPIO23 |
| Servo | signal | GPIO13 |
| Buzzer | + | GPIO27 |

The MFRC522 takes 3.3 V only. Power the servo from 5 V and join the grounds.

## Build it

1. Next to `SmartDoorLock.ino`, copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password in it. Git ignores that file.
2. Open `SmartDoorLock.ino` in the Arduino IDE, choose the board **ESP32 Dev Module** and upload.
3. Open the Serial Monitor at 115200 baud. It prints the address to open on your phone.
4. Tap your card with the page open, copy the number it shows into `CARDS` in the sketch, and upload again.

Libraries, from the Arduino Library Manager: ArduinoJson 7.4.3, ESP32Servo 6.0.0, MFRC522 1.4.12.

## Settings

At the top of `SmartDoorLock.ino`:

| Setting | Default | What it does |
|---|---|---|
| `UNLOCK_MS` | 5000 | How long the latch stays open. |
| `MAX_WRONG`, `LOCKOUT_MS` | 5, 60 s | Wrong cards in a row before scanning pauses. |
| `LOCKED_ANGLE`, `UNLOCKED_ANGLE` | 0, 90 | Servo positions. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Card numbers can be copied with cheap hardware. Use this for a cupboard or a workshop, not as the only lock on a front door.
- Decide how you get in when the power is out.

## Licence

[MIT](LICENSE)
