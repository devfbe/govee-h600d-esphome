# Hardware and light protocol

Everything here was read from firmware 1.00.14 and measured on running bulbs. No bulb was opened,
so the LED driver is identified by its protocol, not by its marking.

| | |
|---|---|
| Model | Govee H600D, GU10, RGB + warm white + cold white, hardware 4.01.00 |
| Chip | ESP32-C3 (one RISC-V core, 160 MHz, 2.4 GHz Wi-Fi), 4 MB flash |
| LED driver | BP5758D type, five constant-current channels |
| Driver bus | two wires, I²C-like: GPIO 4 = clock, GPIO 5 = data |
| Console | UART0 on GPIO 21 (TX) and GPIO 20 (RX) |

## Flash

| Address | Size | Content |
|---|---|---|
| `0x0` | | Govee's bootloader (stays) |
| **`0xC000`** | | **partition table (stays)**, ESPHome's default would be `0x8000` |
| `0xD000` | 24 KB | NVS (settings) |
| `0x13000` | 8 KB | otadata: which slot boots |
| `0x15000` | 4 KB | radio calibration |
| `0x20000` | 1,900,544 | app slot 0 |
| `0x1F0000` | 1,900,544 | app slot 1 |

An update only ever writes the free app slot and otadata.

## The LED frame

17 bytes, most significant bit first, an acknowledge clock after every byte, one start and one stop
condition around the whole frame:

| Byte | Value | Meaning |
|---|---|---|
| 0 | `B0` | address, normal operation |
| 1 | `1F` | all five channels on |
| 2–4 | `08 08 08` | current limit blue, green, red: 8 mA |
| 5–6 | `0D 0D` | current limit warm, cold: 13 mA |
| 7–16 | 5 × 2 bytes | blue, green, red, warm, cold: low 5 bits, then high 5 bits |

Off = a frame with all channels at 0, then `B0 00` (sleep), then `80` (standby).

ESPHome's own `bp5758d` driver leaves out the stop condition when the last data bit is 1. Govee
always sends one, and so does the component in this repository.

## From colour to current

The maths follows the original, without its rounding to whole percent (`components/govee_h600d/levels.h`):

- Colour: each channel is scaled to 0–1023 and trimmed (red 99 %, green 75 %, blue 88 %). If
  red + green + blue exceed 1023, all three are scaled down together.
- White: 2700–6500 K is split linearly between warm and cold. Their sum never exceeds 1023.
- Colour and white LEDs are never on at the same time.
- Dimming is linear, down to 1 % for whites and 5 % for colours.

`tests/levels.csv` holds 599 settings recorded from Govee's original code. `tests/run.sh` checks that the
new code stays within 6 of 1023 steps of them, and checks the limits for all the options below.

### Dimming options

The defaults dim like Govee. `h600d.yaml` offers the options as entities in Home Assistant. Without those
entities, set them on the light itself.

| Option | Default | |
|---|---|---|
| `cie_curve` | `false` | brightness follows CIE 1931 lightness, which looks even to the eye |
| `gamma_correct` | `1.0` | the curve while `cie_curve` is off, 1.0 is linear |
| `extend_low_range` | `false` | 1 % is the lowest step of the LED driver, 1/1023. Mixed colours and whites shift hue in the last few steps, because the driver has no finer resolution |

Mixed colours that reach the R+G+B limit stay at full brightness over the top of the range with linear
dimming, like Govee. With CIE or a gamma other than 1.0 they dim over the whole range.

## What protects the bulb

| Protection | Where | Compared with the original |
|---|---|---|
| Current limit per channel | set by the firmware in every frame | same |
| Sum limits for colours and whites | firmware | same |
| Current reduction from about 145 °C (BP5758D datasheet) | LED driver itself | independent of the firmware |
| Brownout detector, watchdogs | ESP32-C3 | same |
| Restart after 15 minutes without Wi-Fi | firmware | new |
| Other slot after 5 crashes | firmware | new |

The driver protects itself, not directly the LEDs or the power supply. Do not raise the currents or
the limits in `levels.h`.

Chip temperature measured inside the ESP32-C3: 63–74 °C at 100 % brightness, 47–57 °C at 10 %.
