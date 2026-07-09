// ESP32 WiFi Spectrum Visualizer
// Promiscuous-mode 802.11 sniffer -> live per-channel bar spectrum on SH1106 OLED
// Hardware: ESP32 dev board, SH1106 128x64 OLED (I2C, SDA=4/D4, SCL=5/D5)
// ECT field project: RF / embedded / networking. No WiFi join required.
//
// Flash with Arduino ESP32 core (Board: "ESP32 Dev Module").
// OLED uses U8g2lib (install via Library Manager).

#include <U8g2lib.h>
#include <Wire.h>
#include "esp_wifi.h"
#include "esp_event.h"

#define SDA_PIN 4
#define SCL_PIN 5

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

// 2.4 GHz WiFi channels we track (1..13, + a few 5G-ish markers skipped)
const int CHANNELS[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
const int N_CH = sizeof(CHANNELS) / sizeof(CHANNELS[0]);

// Rolling packet count per channel (decays each frame for a "live meter" feel)
volatile unsigned long pktCount[N_CH] = {0};
volatile unsigned long totalPkts = 0;

// Promiscuous callback: bump the bucket for the frame's primary channel
void sniffer(void* buf, wifi_promiscuous_pkt_type_t type) {
  wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)buf;
  if (!pkt) return;
  int ch = pkt->rx_ctrl.channel;
  for (int i = 0; i < N_CH; i++) {
    if (CHANNELS[i] == ch) { pktCount[i]++; break; }
  }
  totalPkts++;
}

void setup() {
  Wire.begin(SDA_PIN, SCL_PIN);
  u8g2.begin();
  u8g2.setFont(u8g2_font_6x10_tf);

  // WiFi in promiscuous (sniffer) mode, no AP association
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&cfg);
  esp_wifi_set_mode(WIFI_MODE_NULL);
  esp_wifi_start();
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&sniffer);
  esp_wifi_set_promiscuous_filter(
    &(wifi_promiscuous_filter_t){ .filter_mask = WIFI_PROMIS_FILTER_MASK_ALL });

  // Seed channel so the radio is active
  esp_wifi_set_channel(CHANNELS[0], WIFI_SECOND_CHAN_NONE);
}

void drawSpectrum() {
  const int barW = 8;
  const int gap = 1;
  const int baseY = 60;
  const int maxH = 48;
  unsigned long peak = 1;
  for (int i = 0; i < N_CH; i++) if (pktCount[i] > peak) peak = pktCount[i];

  for (int i = 0; i < N_CH; i++) {
    int x = 2 + i * (barW + gap);
    int h = (int)((float)pktCount[i] / peak * maxH);
    if (pktCount[i] > 0 && h < 2) h = 2;
    u8g2.drawBox(x, baseY - h, barW, h);
    // channel number every other bar to save space
    if (i % 2 == 0) u8g2.drawStr(x, 63, String(CHANNELS[i]).c_str());
  }
}

void loop() {
  static unsigned long lastDraw = 0;
  static int curCh = 0;

  // Sweep channels so we catch traffic on all of them
  esp_wifi_set_channel(CHANNELS[curCh], WIFI_SECOND_CHAN_NONE);
  curCh = (curCh + 1) % N_CH;
  delay(60);

  if (millis() - lastDraw > 250) {
    lastDraw = millis();
    u8g2.clearBuffer();
    u8g2.drawStr(0, 9, "ESP32 WIFI SPECTRUM");
    u8g2.drawStr(0, 20, ("total: " + String(totalPkts)).c_str());
    drawSpectrum();
    u8g2.sendBuffer();

    // decay so the display reflects *recent* activity, not cumulative
    for (int i = 0; i < N_CH; i++) pktCount[i] = pktCount[i] * 3 / 4;
  }
}
