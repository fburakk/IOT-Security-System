# IoT Based Room Monitoring and Alert System

**Author:** Burak Köse — 20220808009
**Course:** CSE328 — Term Project
**Repository:** https://github.com/fburakk/IOT-Security-System

## 1. Project Summary

This project is an IoT-based acoustic activity and presence alert system built on an ESP32. The device continuously monitors an indoor environment using a PIR motion sensor and a sound sensor, and combines both signals to decide when an alarm should fire. When motion or an abnormally high sound level is detected, a buzzer is triggered as an audible alert. All sensor readings and the system state are streamed to Arduino IoT Cloud, where they can be monitored remotely on a dashboard. The OLED display shows real-time motion status, sound level, and overall system state on the device itself. The user can also remotely turn the buzzer on/off from the cloud dashboard. This combined motion-and-sound approach is designed to reduce false alarms compared to single-sensor security setups.

## 2. Components

| # | Component | Model / Type | Role |
|---|-----------|--------------|------|
| 1 | Microcontroller | ESP32 DOIT DevKit V1 | Reads sensors, runs alarm logic, talks to cloud |
| 2 | Sensor 1 | PIR Motion Sensor (HC-SR501) | Detects human movement (digital) |
| 3 | Sensor 2 | Sound Sensor (KY-037 / KY-038) | Measures ambient sound level (analog) |
| 4 | Display | 0.96" OLED SSD1306 128×64 (I²C) | Shows live motion / sound / status |
| 5 | Actuator | Active Buzzer | Audible alarm |

## 3. Wiring

### Wiring Table (ESP32 GPIO ↔ Component Pin)

| ESP32 Pin | Component | Component Pin | Notes |
|-----------|-----------|---------------|-------|
| 3V3 | PIR sensor | VCC | HC-SR501 also accepts 5V |
| GND | PIR sensor | GND | |
| GPIO 14 | PIR sensor | OUT | Digital input |
| 3V3 (or 5V) | Sound sensor | VCC | |
| GND | Sound sensor | GND | |
| GPIO 34 | Sound sensor | A0 (analog out) | ADC input only |
| GPIO 26 | Buzzer | + (signal) | Digital output |
| GND | Buzzer | − | |
| 3V3 | OLED | VCC | |
| GND | OLED | GND | |
| GPIO 21 | OLED | SDA | I²C data |
| GPIO 22 | OLED | SCL | I²C clock |

I²C address of the OLED is `0x3C`.

### Wiring Diagram

```
                 +---------------------------+
                 |        ESP32 DevKit       |
                 |                           |
   PIR OUT ----> | GPIO14                    |
   SOUND A0 --> | GPIO34 (ADC)              |
   BUZZER +  <- | GPIO26                    |
   OLED SDA <-> | GPIO21                    |
   OLED SCL <-> | GPIO22                    |
                 |   3V3   GND               |
                 +---------------------------+
                     |      |
                     |      +--- GND rail (PIR, Sound, OLED, Buzzer−)
                     +--------- 3V3 rail (PIR, Sound, OLED)
```

A photo of the assembled circuit is in the *Evidence* section.

## 4. Cloud Setup (Arduino IoT Cloud)

**Platform:** Arduino IoT Cloud
**Thing variables (cloud properties):**

| Variable | Type | Permission | Update | Purpose |
|----------|------|-----------|--------|---------|
| `motionDetected` | bool | Read-only | On change | True when PIR detects motion |
| `soundDetected` | bool | Read-only | On change | True when peak sound > threshold |
| `soundLevel` | int | Read-only | On change | Last peak ADC reading from sound sensor |
| `alarmActive` | bool | Read-only | On change | True when motion OR loud sound is detected |
| `buzzerControl` | bool | Read / Write | On change | Manual buzzer trigger from dashboard |

**Dashboard widgets:**

| Widget | Bound variable | Notes |
|--------|----------------|-------|
| Status LED | `motionDetected` | Lights up when motion is detected |
| Status LED | `soundDetected` | Lights up on loud sound |
| Status LED / Indicator | `alarmActive` | Overall alarm state |
| Chart / Gauge | `soundLevel` | Live sound level history |
| Switch | `buzzerControl` | Manually fire the buzzer remotely |

The device is registered as an Arduino IoT Cloud Thing (device ID `8b4dc7c0-4ed5-46e3-831a-3b06a925de92`) and connects over Wi-Fi.

## 5. How to Run

### 5.1 Required libraries (Library Manager)

- `ArduinoIoTCloud`
- `Arduino_ConnectionHandler`
- `Adafruit GFX Library`
- `Adafruit SSD1306`
- `Wire` (bundled with the core)

### 5.2 Board settings

- Install the **ESP32 by Espressif Systems** core in the Boards Manager.
- Select board: **DOIT ESP32 DEVKIT V1** (FQBN `esp32:esp32:esp32doit-devkit-v1`, see [sketch.json](sketch.json)).
- Upload speed: 921600 (default), Flash 4MB.

### 5.3 Wi-Fi and cloud configuration

Credentials live in [arduino_secrets.h](arduino_secrets.h) (this file is git-ignored). Fill in:

```cpp
#define SECRET_SSID            "YourWiFiSSID"
#define SECRET_OPTIONAL_PASS   "YourWiFiPassword"
#define SECRET_DEVICE_KEY      "YourArduinoCloudDeviceKey"
```

The `SECRET_DEVICE_KEY` is shown once when the Thing/device is created in Arduino IoT Cloud — copy it from there.

### 5.4 Build & upload

1. Wire the circuit as in the table above.
2. Open [IOT_may02a.ino](IOT_may02a.ino) in the Arduino IDE (or push it through the Arduino Cloud Editor).
3. Fill in `arduino_secrets.h`.
4. Compile and upload to the ESP32.
5. Open the Serial Monitor at **115200 baud** to see connection logs and live readings.
6. Open the Arduino IoT Cloud dashboard to see the variables update live.

## 6. How It Works

### 6.1 Sensing loop

Every iteration of `loop()`:

1. `ArduinoCloud.update()` syncs cloud variables.
2. The PIR pin (GPIO 14) is read with `digitalRead`. `motionDetected` mirrors that.
3. The sound sensor analog pin (GPIO 34) is sampled 15 times in quick succession; the **peak** value is stored as `soundLevel`. Sampling the peak (rather than a single read) is what makes short, sharp noises detectable.
4. `soundDetected` becomes true when `soundLevel > SOUND_THRESHOLD` (default `120`).
5. `alarmActive = motionDetected || soundDetected`.

### 6.2 Buzzer / actuator logic

The buzzer fires when **either** of these is true:

- The local alarm condition (`alarmActive`) is true, **or**
- The cloud switch `buzzerControl` is on.

A 500 ms cooldown (`COOLDOWN`) between beeps prevents the buzzer from screaming continuously and acts as a soft debounce. When the dashboard switch `buzzerControl` is toggled, the `onBuzzerControlChange()` callback drives the buzzer pin directly so the user gets immediate remote feedback.

### 6.3 Data upload

All five cloud properties are registered as `ON_CHANGE`, so the ESP32 only pushes a value when it actually changes — keeping the cloud traffic and dashboard updates efficient. The dashboard widgets are bound to those same variables, so motion events, sound spikes, and alarm state appear in near real time.

### 6.4 OLED display

The 128×64 SSD1306 shows four lines:

- Title: `IoT Security System`
- `Motion: DETECTED / None`
- `Sound: <value> HIGH/OK`
- `Status: ALARM! / SAFE`

So the device is fully usable as a standalone alarm even if Wi-Fi or the cloud is unavailable — the cloud is a remote monitoring/control layer on top of a self-contained local system.

## 7. Repository Layout

```
.
├── IOT_may02a.ino       # Main sketch (sensor loop, OLED, buzzer logic)
├── thingProperties.h    # Auto-generated Arduino IoT Cloud bindings
├── arduino_secrets.h    # Wi-Fi + cloud key (git-ignored)
├── sketch.json          # Board/FQBN + secret slots
└── README.md            # This document
```

## 8. Evidence

> _Screenshots and demo video to be added by the author._

- Dashboard screenshot(s): _TBA_
- Device / wiring photo: _TBA_
- Short demo video link: _TBA_
