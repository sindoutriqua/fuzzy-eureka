# SerialFlow IDE Official Examples

Official hardware-verified starter sketches for [SerialFlow IDE](https://serialflow.io/en/ide/) and its [Guides & Hardware Tutorials](https://serialflow.io/en/guides/?product=ide).

## How SerialFlow IDE Uses This Repository

When a user opens a tutorial deep link (`https://serialflow.io/ide/open/?template=<template-id>&...` or `serialflow://ide/open?template=<template-id>&...`):

1. If `<template-id>` is bundled in the installed app release, SerialFlow IDE creates the project instantly offline.
2. Otherwise, SerialFlow IDE fetches `<template-id>/` from this repository (`https://github.com/sindoutriqua/fuzzy-eureka.git`), copies only whitelisted plain-text source/config files into the local sketchbook, and opens the project immediately — no App Store release required to ship new tutorial starters.

## Folder Convention for New Examples

Each example lives in a top-level folder whose name is its `templateId` (`^[a-z0-9][a-z0-9-]{0,63}$`):

```text
<template-id>/
  <SketchName>.ino        # Arduino sketch (or platformio.ini + src/ for PlatformIO)
  sketch.yaml             # default_fqbn: <vendor>:<arch>:<board>[:<options>]
```

Guidelines:
- Keep examples self-contained plain text (`.ino`, `.c`, `.cpp`, `.h`, `.hpp`, `.yaml`, `.ini`, `.json`, `.md`, `.txt`). Binaries, symlinks, and build artifacts are rejected by the app fetcher.
- Add each new example to [`examples.json`](./examples.json) with its `id`, `sketchName`, `defaultFqbn`, `family`, and matching tutorial slug.

## Included Examples

| Template ID | Sketch | Default FQBN | Tutorial |
| --- | --- | --- | --- |
| `esp32-cdc-serial` | `ESP32_CDC_Serial.ino` | `esp32:esp32:esp32c3:CDCOnBoot=cdc` | [ESP32-C3 / ESP32-S3 Native USB CDC](https://serialflow.io/en/guides/esp32-c3-s3-usb-cdc-serial/) |
| `uno-blink-serial` | `UnoBlinkSerial.ino` | `arduino:avr:uno` | [Arduino Uno R3 & CH340 USB OTG](https://serialflow.io/en/guides/arduino-uno-ch340-otg/) |
| `esp8266-blink-plotter` | `ESP8266BlinkPlotter.ino` | `esp8266:esp8266:nodemcuv2` | [ESP8266 NodeMCU & Serial Plotter](https://serialflow.io/en/guides/esp8266-nodemcu-serial-plotter/) |
| `esp32-s3-ota` | `ESP32S3_WiFiOTA.ino` | `esp32:esp32:esp32s3:CDCOnBoot=cdc` | [ESP32-S3 Wi-Fi ArduinoOTA](https://serialflow.io/en/guides/esp32-s3-wifi-ota/) |
| `rp2040-serial-hello` | `PicoSerialHello.ino` | `rp2040:rp2040:rpipico` | [Raspberry Pi Pico & Pro Micro USB Recovery](https://serialflow.io/en/guides/rp2040-promicro-usb-recovery/) |
| `esp32s3-esp-console` | `ESP32S3_EspConsole.ino` | `esp32:esp32:esp32s3` | [ESP32-S3 esp_console on Android](https://serialflow.io/en/guides/esp32-s3-esp-console-android/) |
| `nrf52840-vt100-console` | `Nrf52840_VT100_Console.ino` | `adafruit:nrf52:feather52840` | [nRF52840 VT100 Console on Android](https://serialflow.io/en/guides/nrf52840-vt100-console-android/) |

> **Hardware tip for `nrf52840-vt100-console`:** Adafruit TinyUSB CDC waits for `DTR` before `(bool)Serial` becomes true. In SerialFlow Terminal's Console Extra Keys bar, scroll right and tap **`DTR`** to start the `ESC[6n]` VT100 handshake and `nrf52>` prompt.

## License

MIT — see [`LICENSE`](./LICENSE).
