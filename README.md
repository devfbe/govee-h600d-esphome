<div align="center">

<img src="docs/banner.svg" alt="H600D // ESPHome: your own firmware for the Govee GU10 bulb" width="900">

**ESPHome firmware for the Govee H600D bulb. Installed over Wi-Fi, without opening it.**

[![build](https://github.com/devfbe/govee-h600d-esphome/actions/workflows/ci.yml/badge.svg)](https://github.com/devfbe/govee-h600d-esphome/actions/workflows/ci.yml)
[![ESPHome](https://img.shields.io/badge/ESPHome-2026.12.2-18bcf2?logo=esphome&logoColor=white)](https://esphome.io)
[![chip](https://img.shields.io/badge/chip-ESP32--C3-e7352c?logo=espressif&logoColor=white)](docs/hardware.md)
[![license](https://img.shields.io/badge/license-MIT-green)](LICENSE)

[Quick start](#quick-start) · [First install](docs/first-install.md) · [Hardware](docs/hardware.md) · [The story, with diagrams](https://becker.koeln/ai/govee-esphome.html)

</div>

---

## Why

The bulbs kept dropping off Wi-Fi, one after another, and only a power cycle brought them back. Firmware
1.00.14 is the latest one and has no Wi-Fi watchdog. Its ESP-IDF 5.1.2 predates a fix for *"Wi-Fi can not RX
anymore"*, which is our best explanation for the drops. Instead of throwing the bulbs away, we gave them
new firmware.

**Status:** ten bulbs converted on 2026-12-24, all through the update path described here, none lost.
Long-term proof that the drops are gone is still open.

## What you get

| | Govee 1.00.14 | This firmware |
|---|---|---|
| Control | Govee app, Matter | Home Assistant, local, encrypted |
| Colours and white tones | RGB, 2700–6500 K | the same dimming and current limits; other curves optional |
| Wi-Fi lost | stays offline | restarts after 15 minutes |
| No Wi-Fi at all | – | opens its own rescue network |
| Crash loop | – | returns to the firmware in the other slot |
| Chip temperature | – | sensor in Home Assistant |
| Bluetooth | yes | **none, not compiled in** |
| Cloud | update check | none |
| Size | 1,648,176 bytes | about 898,000 bytes |

After the switch there is **no Matter and no Govee app** any more.

### What the bulb speaks

| Protocol | Port | Purpose |
|---|---|---|
| ESPHome native API | 6053/tcp | control and state, encrypted with your own key (Noise) |
| ESPHome OTA | 3232/tcp | firmware updates, encrypted and authenticated |
| mDNS | 5353/udp | discovery by Home Assistant |
| Setup page | 80/tcp | only while the rescue network is open |

## Quick start

You need Linux with Podman or Docker.

```bash
git clone https://github.com/devfbe/govee-h600d-esphome
cd govee-h600d-esphome
scripts/make-secrets.sh     # asks for your Wi-Fi, generates all keys
scripts/build.sh            # builds and checks the image
```

- **The bulb still runs Govee's firmware:** follow [docs/first-install.md](docs/first-install.md).
- **The bulb already runs ESPHome:** `scripts/update.sh 192.168.1.50`

> [!WARNING]
> Tested with **H600D, hardware 4.01.00, firmware 1.00.14** only. Other models can have other chips, pins
> and current limits. The built image contains your Wi-Fi password in plain text, so do not share it.

## Scripts

| | |
|---|---|
| `scripts/make-secrets.sh` | creates `secrets.yaml` |
| `scripts/build.sh` | builds, then checks the size and the partition table address |
| `scripts/update.sh <ip>...` | updates any number of bulbs at once |
| `scripts/bulbs.sh status <ip>...` | name, version, chip temperature, light |
| `scripts/bulbs.sh dim <percent> <ip>...` | brightness of all bulbs |
| `scripts/bulbs.sh colors <ip>...` | shows every colour once, then restores the light |
| `first-install/prepare.sh` | checks the image and prepares your web server |
| `tests/run.sh` | compares the light maths with the original firmware |

One image fits all bulbs: each one appends the end of its MAC address to its name (`h600d-xxxxxx`).

## The one thing you must not change

Govee's partition table is at **`0xC000`**, ESPHome expects it at `0x8000`. With the wrong value the bulb
restarts forever and only a cable helps. `h600d.yaml` sets it, and `scripts/build.sh` refuses an image
without it.

## How it was tested

- The channel maths matches Govee's original code to within 6 of 1023 steps for all 599 settings in
  `tests/levels.csv`. Govee rounds brightness to whole percent, this firmware does not.
- In an emulator, the LED commands of both firmwares were compared on the wire.
- In an emulator, Govee's own update code wrote the image, verified it and switched over.
- The way back to Govee's firmware after a crash loop was tested from both slots.
- Every push builds the firmware on GitHub.

The emulator tests need a copy of Govee's firmware. It is not ours to share, so they are not in this
repository.

## Ideas

Not built in. All of these are standard ESPHome components, and each one **builds for this bulb**.
Only motion detection has been tried on real bulbs so far.

| Idea | ESPHome component | Image size | Share of the slot |
|---|---|---|---|
| This firmware, for comparison | – | 898,176 | 47 % |
| Bulbs and remotes talk directly to each other, without router or Home Assistant | `espnow` | 911,936 | 48 % |
| Each bulb opens its own VPN tunnel | `wireguard` | 952,912 | 50 % |
| Motion detection from changes in the Wi-Fi signal, no extra sensor | `espectre` | 1,021,536 | 54 % |
| Web page on the bulb plus MQTT | `web_server`, `mqtt` | 1,106,416 | 58 % |

We ran motion detection on six bulbs for one evening (2026-12-24) and removed it again: we do not need
it, and it keeps the Wi-Fi radio awake. What we saw:

- `detection_algorithm: high_accuracy` with `traffic_generator_mode: wifi_raw` was quiet in an empty
  room and went to 1.00 within seconds when somebody walked in.
- It sees movement, not presence: somebody who sits still is invisible. The state toggles every few
  seconds, so give it a hold time in Home Assistant before you use it.
- About 190 KB of heap stay free. The chip runs 5 to 9 °C warmer at 10 % brightness, because the
  radio no longer sleeps. The `sensing` switch does not change that, only an image without `espectre` does.
- `movement` changes several times a second. Publish a peak instead, or it floods the recorder:
  `filters: [ { max: { window_size: 60, send_every: 60, send_first_at: 60 } } ]` (one value per 15 s).

Without any new firmware, Home Assistant can already use the bulbs for wake-up light, white tones that
follow the sun, or a red flash when an alarm fires.

## License

[MIT](LICENSE). Not a Govee product and not affiliated with Govee. Use at your own risk.
