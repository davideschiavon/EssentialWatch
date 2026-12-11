#pragma once
// Home page background: one picture per part of the day. The five built-in pictures (bg_images.h) can each be
// replaced from the web page; a user picture is stored in the data partition as raw RGB565, 410x502 (the browser
// does the scaling and conversion). cfg.bgMode: 0 black, 1 by time of day, 2..6 always the same slot.
// cfg.bgVis: visibility of the picture over black, 0-100 %.

#include <LittleFS.h>
#include "img_converters.h"   // jpg2rgb565 (part of the ESP32 core)
#include "bg_images.h"

#define BG_SLOTS 5
#define BG_BYTES ((size_t)SCR_W * SCR_H * 2)

uint32_t bgRev = 0;   // changes when a user picture is stored or removed

bool bgMount(bool format) {
  static int8_t ok = -1;   // -1 not tried yet
  // formatted only when the first picture is uploaded; a failed mount is not repeated at every frame
  if (ok < 0 || (!ok && format)) ok = LittleFS.begin(format);
  return ok;
}
String bgPath(int slot) { return String("/bg") + slot + ".565"; }
bool bgIsOwn(int slot) { return bgMount(false) && LittleFS.exists(bgPath(slot)); }
void bgRemove(int slot) {
  if (bgIsOwn(slot)) { LittleFS.remove(bgPath(slot)); bgRev++; }
}

// Slot to show now (-1 = no picture). Morning 6-10, day 10-15, afternoon 15-17, sunset 17-20, night 20-6.
int bgSlot() {
  if (cfg.night || !cfg.bgMode || !cfg.bgVis) return -1;   // night: nothing but black
  if (cfg.bgMode >= 2) return cfg.bgMode - 2;
  if (!clockValid()) return 1;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  const int h = t.tm_hour;
  return h >= 6 && h < 10 ? 0 : h >= 10 && h < 15 ? 1 : h >= 15 && h < 17 ? 2 : h >= 17 && h < 20 ? 3 : 4;
}

// Blends the picture of the slot over the (black) framebuffer
void bgDraw(int slot) {
  uint16_t *img = (uint16_t *)heap_caps_malloc(BG_BYTES, MALLOC_CAP_SPIRAM);
  if (!img) return;
  bool ok = false;
  if (bgIsOwn(slot)) {
    File f = LittleFS.open(bgPath(slot), "r");
    ok = f && f.size() == BG_BYTES && f.read((uint8_t *)img, BG_BYTES) == BG_BYTES;
  }
  if (!ok) ok = jpg2rgb565(BG_JPG[slot], BG_JPG_LEN[slot], (uint8_t *)img, JPG_SCALE_NONE);
  if (ok) {
    uint16_t *fb = cv->getFramebuffer();
    const int a = cfg.bgVis * 256 / 100;
    for (int y = 0; y < SCR_H; y++)
      for (int x = 0; x < SCR_W; x++) {
        uint16_t c = img[(size_t)y * SCR_W + x];
        fb[fbi(x, y)] = mix565(0, c, a);
      }
  }
  free(img);
}

// Background of every page: black plus the picture of the slot. Composed only when something changes, then copied.
void drawBackdrop() {
  static uint16_t *cache = nullptr;
  static uint32_t key = 0xFFFFFFFF;
  uint16_t *fb = cv->getFramebuffer();
  const int slot = bgSlot();
  const uint32_t want = (((bgRev * 8 + slot + 1) * 128 + cfg.bgVis) * 4 + cfg.theme) * 4 + cfg.rot;
  if (!cache) cache = (uint16_t *)heap_caps_malloc(BG_BYTES, MALLOC_CAP_SPIRAM);
  if (cache && key == want) { memcpy(fb, cache, BG_BYTES); return; }
  cv->fillScreen(0x0000);
  if (slot >= 0) bgDraw(slot);
  if (cache) { memcpy(cache, fb, BG_BYTES); key = want; }
}
