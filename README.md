# Musical Slider

A tiny ESP32 synth: hold the button and slide the potentiometer to sweep a sine
tone across one octave (C4–C5). Audio is generated on the ESP32 and played
through a HXJ8002 mono amplifier and speaker.

The tone is produced with delta-sigma ("no DAC") output — the ESP32 shifts a
1-bit bitstream out of a single GPIO, which an RC low-pass filter smooths back
into an analog signal before it reaches the amplifier.

## Hardware

- **ESP32** dev board
- **HXJ8002** mono audio amplifier + small speaker
- **Potentiometer** (10 kΩ works well) — sets the pitch
- **Button** (momentary push button) — gates the sound
- RC low-pass filter for the audio output (e.g. 1 kΩ + 100 nF)

### Wiring

| Component        | ESP32 pin | Notes                                                    |
| ---------------- | --------- | -------------------------------------------------------- |
| Potentiometer    | GPIO 35   | ADC input, input-only pin. Wiper to GPIO, ends to 3V3/GND |
| Button           | GPIO 27   | Uses internal pull-down; other side to 3V3 (active high) |
| Audio out        | GPIO 25   | Delta-sigma bitstream → RC low-pass → HXJ8002 `IN`        |
| HXJ8002 power    | 3V3 / GND | Plus speaker across the amplifier output                 |

## How it works

The firmware (`main/main.cpp`) runs an Arduino-style `setup()`/`loop()` on top of
ESP-IDF via the Arduino-as-component layer, and uses
[ESP8266Audio](components/ESP8266Audio)'s `AudioOutputI2SNoDAC` to stream audio.

Each `loop()` iteration:

1. Reads the button (GPIO 27). If it's not held, silence is queued and the
   oscillator phase is reset.
2. Reads the potentiometer (GPIO 35, 12-bit ADC, 0–4095) and maps it linearly
   across **C4 (261.63 Hz)** to **C5 (523.25 Hz)**.
3. Feeds a batch of sine samples into the I2S DMA at 44.1 kHz. The oscillator
   phase is kept continuous across iterations so pitch changes don't click.

## Building & flashing

This is an [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) project
(target: `esp32`). With the IDF environment sourced:

```sh
idf.py set-target esp32   # first time only
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Managed components (Arduino-ESP32 and audio codecs) are fetched automatically
from the component registry using `dependencies.lock`. The generated
`sdkconfig` is produced from `sdkconfig.defaults`.

## Usage

1. Power on the board.
2. **Hold the button** to start the tone.
3. **Turn the potentiometer** to slide the pitch from C4 up to C5.
4. Release the button to silence it.
