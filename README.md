# ESP32-C6 Environmental Monitor

Firmware for a connected temperature and humidity monitor built on the **ESP32-C6** with **ESP-IDF** and **FreeRTOS**.

The device reads a DHT20 sensor and shows the readings on a 0.96" TFT display. It publishes them to an MQTT broker over **TLS (MQTTS)** and writes them to a microSD card, with each log entry carrying an **HMAC-SHA256** tag. You configure it at runtime from a **web page served over HTTPS** by the device itself, so changing settings needs no recompilation.

> Final project for the *Connected Devices* (Dispositivos Conectados) course, University of Aveiro, 2025/26.

<!-- Add a photo or GIF of the assembled circuit here, e.g.:
![Assembled prototype](docs/prototype.jpg)
-->

## Features

- **Sensing**: temperature and humidity from a DHT20 sensor over I²C, at an interval you can configure.
- **Local display**: ST7735S 160×80 TFT driven by a custom SPI driver (`components/st7735_driver`). A push button switches between two screens:
  - **Status**: Wi-Fi, MQTT broker connection and uptime.
  - **Sensor**: temperature, humidity and a COLD / NORMAL / HOT label.
- **Brightness control**: a potentiometer read by the ADC (one-shot mode) sets the backlight through LEDC PWM.
- **MQTT over TLS**: readings are published as JSON to `/esp32/sensor`, and the broker's certificate is verified against an embedded CA.
- **HTTPS configuration portal**: the device serves a configuration page at `https://<device-ip>/configpage` where you can set Wi-Fi, broker, read interval and log path. Saving writes `user_settings.json` to the SD card and reboots the device.
- **Wi-Fi AP or STA mode**: the device either creates its own WPA3 access point or joins an existing network.
- **Tamper-evident logging**: every reading is written to the SD card with an HMAC-SHA256 tag. The key is read from an eFuse key block.
- **Signed factory settings**: the device ID and MAC are checked against an HMAC on boot, and the firmware refuses to run if they have been modified.
- **Status LED**: the on-board WS2812 RGB LED is green when idle, yellow while transmitting and red on error.
- **Power saving**: Wi-Fi modem sleep and an energy-saving mode that halves backlight brightness.
- **Network fault tolerance**: readings are buffered in a FreeRTOS queue while the broker is unreachable.

## Architecture

```mermaid
flowchart LR
    subgraph HW[Hardware]
        DHT20[DHT20<br/>temp / humidity]
        POT[Potentiometer]
        BTN[Push button]
    end

    subgraph ESP[ESP32-C6 · FreeRTOS]
        READ[Sensor task]
        BRIGHT[Brightness task]
        UI[Display task]
        PUB[MQTT publish task]
        HTTPS[HTTPS server]
        SEC[HMAC · eFuse key]
    end

    DHT20 -- I²C --> READ
    POT -- ADC --> BRIGHT
    BTN -- GPIO IRQ --> UI
    READ -- queue --> UI
    READ -- queue --> PUB
    READ --> SEC --> SD[(microSD<br/>signed logs + settings)]
    BRIGHT -- LEDC PWM --> TFT[ST7735 TFT]
    UI -- SPI --> TFT
    PUB -- MQTT over TLS --> BROKER[(MQTT broker)]
    USER[Browser] -- HTTPS --> HTTPS --> SD
```

Data path: **sensors → ESP32-C6 → MQTT/TLS → broker**. Configuration path: **browser → HTTPS → JSON on the SD card**.

## Hardware

| Component | Interface | ESP32-C6 pins |
|---|---|---|
| ESP32-C6 development board | — | — |
| DHT20 temperature/humidity sensor | I²C (addr `0x38`, 100 kHz) | SDA `GPIO6`, SCL `GPIO7` |
| ST7735S 0.96" 160×80 TFT (e.g. Adafruit Mini TFT) | SPI2 | MOSI `GPIO19`, SCLK `GPIO21`, CS `GPIO22`, DC `GPIO2`, RST `GPIO3`, backlight `GPIO15` (PWM) |
| microSD card module | SPI2 (shared bus) | MOSI `GPIO19`, MISO `GPIO20`, SCLK `GPIO21`, CS `GPIO18` |
| Potentiometer (backlight brightness) | ADC1 channel 0 | `GPIO0` |
| Push button (switch screen/mode) | GPIO, falling-edge interrupt, internal pull-up | `GPIO1` |
| WS2812 RGB LED (on-board) | RMT | `GPIO8` |

## Project structure

```
├── main/
│   ├── main.c                 # Task creation and system start-up
│   ├── code/                  # Modules: DHT20, ADC, TFT, Wi-Fi, MQTT/TLS, HTTPS, file system, security
│   ├── include/               # Module headers and pin definitions
│   ├── certs/                 # TLS certificates (see "Certificates" below)
│   └── Kconfig.projbuild      # menuconfig options (mount points, defaults)
├── components/st7735_driver/  # Custom SPI driver and graphics for the ST7735S
├── storage/html/              # Configuration web page, flashed into a FAT partition
├── config/                    # Example JSON files to copy to the microSD card
├── partitions.csv             # nvs + factory app (2 MB) + FAT "storage" partition
└── sdkconfig.defaults
```

## Building and flashing

Requirements: **ESP-IDF v5.5** (tested with v5.5.1). The `espressif/led_strip` component is downloaded automatically by the component manager.

### 1. Certificates

The HTTPS server needs a certificate and private key, which are **not** included in the repository. Generate a self-signed pair:

```bash
openssl req -newkey rsa:2048 -nodes -x509 -days 3650 \
  -keyout main/certs/prvtkey.pem \
  -out main/certs/servercert.pem \
  -subj "/CN=esp32c6-env-monitor"
```

`main/certs/mosquitto.org.crt` is the public CA certificate of `test.mosquitto.org`. If you use your own broker, replace it with that broker's CA certificate.

### 2. Build and flash

```bash
idf.py set-target esp32c6
idf.py build
idf.py -p <PORT> flash monitor
```

The configuration web page in `storage/` is packed into a FAT image and flashed together with the firmware.

### 3. Prepare the microSD card

Copy the example files from `config/` to the root of the card and edit them:

| File on the SD card | Contents |
|---|---|
| `user_settings.json` | Read interval (s), Wi-Fi SSID and password, Wi-Fi mode (`AP` or `STA`), broker URI, log file path |
| `factory_settings.json` | Device ID and MAC address |
| `factory_settings.hmac` | HMAC of the factory settings |

To generate `factory_settings.hmac`, uncomment `sign_factory_settings()` in `app_main()` and boot the device once. Then comment it out again.

The HMAC key is read from eFuse block `KEY5`. On a real deployment, burn a random 256-bit key into that block with `espefuse.py`. Burning eFuses is permanent.

## Usage

1. Power the board. In **AP mode** it creates a WPA3 Wi-Fi network named after `wifi_name`; in **STA mode** it joins that network.
2. Open `https://<device-ip>/configpage` and accept the self-signed certificate warning. In AP mode the device IP is usually `192.168.4.1`.
3. Subscribe to the readings:

```bash
mosquitto_sub -h <broker> -p 8883 --cafile <ca.crt> -t /esp32/sensor
```

Example payload:

```json
{"temperature": 23.97, "humidity" : 61.43 }
```

## Authors

- André Brito
- Tiago Ramos
