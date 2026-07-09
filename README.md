# esp32-wifi-spectrum

A live 2.4 GHz WiFi spectrum visualizer built on the ESP32. It runs the radio in
promiscuous (sniffer) mode — no WiFi join, no credentials — and draws a real-time
per-channel packet-activity bar graph on a little SH1106 OLED.

Field: Electronics & Computer Tech — RF / embedded / networking. Built as a
hands-on demo of how crowded the 2.4 GHz band actually is where you stand.

## What it does

- Sniffs 802.11 frames across channels 1–13 (promiscuous mode, `esp_wifi`)
- Buckets packet counts per channel and renders a decaying live bar spectrum
- Sweeps all channels on a timer so traffic on every channel is captured
- Shows total frame count on the OLED

## Hardware

| Part | Note |
|------|------|
| ESP32 dev board | any ESP32 (Dev Module) |
| SH1106 128×64 OLED | I2C, common 0.96" blue/white |
| Jumper wires | — |

### Wiring

```
ESP32          SH1106 OLED
------         -----------
GPIO 4 (D4)  -> SDA
GPIO 5 (D5)  -> SCL
3V3          -> VCC
GND          -> GND
```

## Flash

1. Arduino IDE → Board: **ESP32 Dev Module**
2. Install **U8g2** library (Library Manager)
3. Open `esp32_wifi_spectrum.ino`, compile, upload
4. Watch the OLED. Walk around — the bars move as nearby APs/clients talk.

No SSID or password needed. The ESP32 never associates with a network; it only
listens.

## Notes

- Packet counts decay each frame (×3/4) so the display shows *recent* activity,
  not a cumulative total.
- Channel sweep delay is 60 ms; draw refresh is 250 ms. Tune to taste.
- For educational / lab use. Know your local rules on RF monitoring.

## License

MIT
