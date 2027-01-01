# Kanti TTS for ESPHome

**A small English voice that speaks offline, on the ESP32-S3 itself.** Your ESPHome device says "The washing is done" with no cloud, no API key and no text to speech server. The engine and the voice take about 520 KB of flash and 160 KB of RAM in the memory-saving build used here.

[![Type a sentence and hear it made in your browser](https://raw.githubusercontent.com/kantiai/kanti-tts/main/assets/card.png)](https://kantiai.com/?utm_source=esphome&utm_medium=listing)

[Hear it at kantiai.com](https://kantiai.com/?utm_source=esphome&utm_medium=listing) · [For Home Assistant itself](https://github.com/kantiai/kanti-tts-homeassistant) · [A voice of your own](https://kantiai.com/for-products/)

## Add it

```yaml
external_components:
  - source: github://kantiai/kanti-tts-esphome@v1.0.3

kanti_tts:
  speaker: amp        # the id of any ESPHome speaker
```

## Make it talk

```yaml
binary_sensor:
  - platform: gpio
    pin: GPIO10
    name: Front door
    on_press:
      - kanti_tts.speak: "The front door is open."
```

The text can be a template:

```yaml
- kanti_tts.speak: !lambda |-
    return "It is " + to_string((int) id(room).state) + " degrees.";
```

[example/voice.yaml](example/voice.yaml) is a whole device. It also gives Home Assistant an action, so any automation can make the device speak:

```yaml
action: esphome.kanti_speak
data:
  message: The washing is done.
```

## What you need

- An ESP32-S3 with PSRAM. Most boards sold as N16R8 or N8R8 are right.
- A speaker that ESPHome can use, for example a MAX98357A amplifier on I2S. Let it play 24000 Hz, as the example does, or put a `resampler` speaker in front of it.

| ESP32-S3 | MAX98357A |
|---|---|
| GPIO4 | BCLK |
| GPIO5 | LRC |
| GPIO6 | DIN |
| 5V, GND | VIN, GND |

## Options

| Option | |
|---|---|
| `speaker` | Required. The id of a [speaker](https://esphome.io/components/speaker/). |
| `on_finished` | Actions to run after each text was spoken. |

The device makes the whole line first and then plays it, so a long text starts later. Up to four texts wait in line.

## What is tested

Every change is compiled with ESPHome 2026.9 and 2026.12, and the voice speaks 50 sentences on a computer where every sample is compared. It was not tried on a real board by us yet. If something is wrong on yours, please [tell us](https://github.com/kantiai/kanti-tts-esphome/issues).

## Licence

Apache-2.0 for the code and the voice. Keep [NOTICE](NOTICE) and [CMUDICT-LICENSE](CMUDICT-LICENSE) with it.
