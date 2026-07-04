# Pocket Voice Recorder

A pocket device that records voice notes to SD, uploads them over WiFi to your PC, where Whisper transcribes them offline into markdown notes. Command clips (hold the second button) get routed to lists like `shopping-list.md` or `todo.md`.

```
[REC press] -> WAV on SD (/queue) -> WiFi -> PC server -> faster-whisper -> VoiceNotes/note_*.md
[CMD hold ] -> cmd_*.wav ---------------------------------> keyword router -> todo.md / shopping-list.md / ...
```

## Parts list

| Part | Notes | ~Cost |
|---|---|---|
| ELEGOO ESP32 DevKit (USB-C) | you have it | — |
| Micro-SD SPI module + card | you have it; any card ≤32 GB, FAT32 | — |
| 0.96" SSD1306 OLED, I2C | you have it | — |
| 3× 6 mm tactile buttons | from your starter kit | — |
| **INMP441 I2S microphone** | buy this — analog mics sound terrible on ESP32 | ~3 € |
| LiPo 1000 mAh (~50×34×7 mm) | fits the printed battery pocket | ~8 € |
| TP4056 USB-C charger board (with protection) | charging | ~2 € |
| MT3608 boost converter | LiPo 3.7 V → 5 V into ESP32 VIN | ~2 € |
| 2× 100 kΩ resistors | optional battery voltage divider | — |
| 4× M2×8 self-tapping screws | lid | — |

## Wiring

| Component | Component pin | ESP32 |
|---|---|---|
| INMP441 | VDD | 3V3 |
| | GND, L/R | GND (L/R to GND = left channel) |
| | SCK | GPIO 26 |
| | WS | GPIO 25 |
| | SD | GPIO 33 |
| SD module | VCC | 5V (VIN) — use 3V3 if your module has no regulator |
| | CS | GPIO 5 |
| | SCK / MOSI / MISO | GPIO 18 / 23 / 19 |
| OLED | VCC / GND | 3V3 / GND |
| | SDA / SCL | GPIO 21 / 22 |
| Button REC | one leg | GPIO 32, other leg GND |
| Button CMD | one leg | GPIO 27, other leg GND |
| Button MENU | one leg | GPIO 14, other leg GND |
| Battery sense (optional) | BAT+ —100k—•—100k— GND | • to GPIO 35 |

Power chain: LiPo → TP4056 (B+/B−) → OUT± → MT3608 (set to 5.0 V **before** connecting) → ESP32 VIN/GND. USB-C on the TP4056 charges; USB-C on the ESP32 is for flashing.

## Firmware (`firmware/`)

1. Install [PlatformIO](https://platformio.org/) (VS Code extension).
2. Copy `src/Secrets.example.h` → `src/Secrets.h`, fill in WiFi + server IP.
3. `pio run -t upload`

Controls: REC short-press toggles a note · CMD hold = push-to-talk command · MENU short = sync now, long = sleep. Device deep-sleeps after 60 s idle; REC wakes it. Recordings always land on SD first — no WiFi needed in the field.

## PC server (`server/`)

```
cd server
pip install -r requirements.txt
python app.py        # listens on port 8756
```

First upload downloads the Whisper model (~500 MB for "small"), after that it's fully offline. Notes appear in `AINotes/VoiceNotes/`. Set the folder/model via env vars `PR_NOTES_DIR`, `PR_WHISPER_MODEL`. Allow port 8756 through Windows Firewall, and give your PC a static/reserved IP so `Secrets.h` stays valid.

Command phrases (edit `router.py` to add more): start the clip with **"shopping …"**, **"todo …"**, or **"idea …"** — the rest of the sentence is appended to the matching list. Unmatched commands go to `commands-unrouted.md`.

## Case (`case/`)

`case_bottom.stl` + `case_lid.stl`, external 96 × 56 × 27 mm. Print in PLA or PETG, 0.2 mm layers, no supports (lid prints face-down as exported). `pocket_recorder_case.scad` is the parametric source — tweak dimensions in OpenSCAD, or rerun `generate_stl.py`.

Interior layout (top view):

```
 +------------------------------------------+
 |  [OLED 27x27]        (mic under lid)     |   lid: OLED window, 3 button
 |  (o) (o) (o) buttons                     |   holes, 3x3 mic hole grid
 |------------------------------------------|
 |  ESP32 on rails      | battery pocket    |   body: USB cutout in front
 |  (USB-C -> front)    | LiPo + TP4056     |   wall, 4 corner screw posts
 |  SD module on top of battery (foam pad)  |
 +------------------------------------------+
```

Assembly: solder wires (~6 cm) instead of jumper cables to save space. ESP32 sits on the two rails, USB-C facing the front cutout. Battery in its pocket, TP4056 + MT3608 beside/on it (double-sided tape or a dab of hot glue), SD module on top with a foam pad. OLED screws or hot-glues to the four posts under the lid window; buttons glue under the three lid holes so their caps poke through; INMP441 glues under the mic hole grid, holes facing out. Close with four M2 screws.

## Ideas for later

Print daily notes on receipt paper, wake-word instead of buttons, phone-hotspot sync when away for days, pipe `commands-unrouted.md` into an LLM for smarter intent parsing.
