#pragma once
// Page 1: the home screen, drawn over the background of every page (bg.h).
// Logo, time and date, AWA | compass with AWS | TWS, and a footer with
// battery, NMEA link and water temperature, over the picture of the time of day (bg.h).
// Included by the main sketch in place of the old analog clock.

#include "es_logo.h"

void drawIcon(const EsIcon &ic, int x, int y, uint16_t col, int alpha);

struct HomePal { uint16_t line, dial, fg, soft, dim, acc, acc2, tick; };

// The colours of the theme, under the names used on this page
static HomePal homePal() {
  return {cfg.theme == THEME_DAY ? rgb565(28, 84, 138) : TH.border, TH.bg, TH.fg, TH.mfg, TH.border, TH.pri, TH.yel, TH.mfg};
}

// Is the point inside the panel outline (rounded rectangle) shrunk by m pixels?
static bool homeInside(float x, float y, float m) {
  const float r = PANEL_CORNER_R - m;
  const float dx = fabsf(x - SCR_W / 2) - (SCR_W / 2 - m - r), dy = fabsf(y - SCR_H / 2) - (SCR_H / 2 - m - r);
  if (dx > r || dy > r) return false;
  return dx <= 0 || dy <= 0 || dx * dx + dy * dy <= r * r;
}

// Bezel: 60 ticks following the outline of the panel (none at the bottom, where the page dots are)
static void homeBezel(const HomePal &p) {
  for (int i = 0; i < 60; i++) {
    if (i >= 27 && i <= 33) continue;
    const float a = i * 6 * DEG_TO_RAD, ux = sinf(a), uy = -cosf(a);
    float lo = 0, hi = SCR_H;
    for (int k = 0; k < 14; k++) {
      float mid = (lo + hi) / 2;
      if (homeInside(SCR_W / 2 + ux * mid, SCR_H / 2 + uy * mid, 5)) lo = mid; else hi = mid;
    }
    const bool big = i % 5 == 0;
    const float len = big ? 14 : 7;
    const int x0 = lroundf(SCR_W / 2 + ux * lo), y0 = lroundf(SCR_H / 2 + uy * lo);
    const int x1 = lroundf(SCR_W / 2 + ux * (lo - len)), y1 = lroundf(SCR_H / 2 + uy * (lo - len));
    cv->drawLine(x0, y0, x1, y1, big ? p.tick : p.line);
    if (big) {
      cv->drawLine(x0 + 1, y0, x1 + 1, y1, p.tick);
      cv->drawLine(x0, y0 + 1, x1, y1 + 1, p.tick);
    }
  }
}

// The dolphin of the EssentialSail logo
static void homeLogo(int x0, int y0) {
  uint16_t *fb = cv->getFramebuffer();
  for (int y = 0; y < LOGO_SIZE; y++)
    for (int x = 0; x < LOGO_SIZE; x++) {
      const int a = LOGO_a[y * LOGO_SIZE + x];
      if (!a) continue;
      uint16_t c = LOGO_rgb[y * LOGO_SIZE + x];
      const size_t i = fbi(x0 + x, y0 + y);
      fb[i] = mix565(fb[i], c, a + (a >> 7));
    }
}

// Compass: rose turning with the heading (north up without it), arrow = apparent wind from the bow, centre = AWS
static void homeCompass(const HomePal &p, int cx, int cy) {
  const int R = 96;
  roundRectBlend(cx - R, cy - R, 2 * R + 1, 2 * R + 1, R, R, R, R, p.dial, 170);   // the picture shows through
  bandArc(cx, cy, R - 4, R, 216, 352, p.acc);
  bandArc(cx, cy, R - 4, R, 8, 28, p.dim);
  bandArc(cx, cy, R - 4, R, 28, 130, p.acc2);
  bandArc(cx, cy, R - 4, R, 142, 218, p.dim);

  const float hd = hdg.ok() ? hdg.v : 0;
  int x0, y0, x1, y1;
  for (int c = 0; c < 360; c += 10) {
    if (c % 90 == 0) continue;   // the letters go there
    pol(cx, cy, R - 10, c - hd, x0, y0);
    pol(cx, cy, R - (c % 30 == 0 ? 21 : 17), c - hd, x1, y1);
    cv->drawLine(x0, y0, x1, y1, p.soft);
  }
  const char *rose[4] = {"N", "E", "S", cfg.lang == L_EN ? "W" : "O"};
  tFont(&F_HEAD);
  tColor(p.fg);
  for (int i = 0; i < 4; i++) {
    pol(cx, cy, R - 17, i * 90 - hd, x0, y0);
    tCC(rose[i], x0, y0);
  }

  if (awa.ok()) {
    int tx, ty, nx, ny;
    pol(cx, cy, 74, awa.v, tx, ty);
    pol(cx, cy, 57, awa.v, nx, ny);
    pol(cx, cy, 49, awa.v - 15, x0, y0);
    pol(cx, cy, 49, awa.v + 15, x1, y1);
    cv->fillTriangle(tx, ty, x0, y0, nx, ny, p.acc);
    cv->fillTriangle(tx, ty, x1, y1, nx, ny, p.acc);
  }

  tFont(&F_NUM_C);
  tColor(p.acc);
  tCC(fv(aws), cx, cy + 2);
  tFont(&F_TEXT);
  tColor(p.soft);
  tCC("AWS kn", cx, cy + 35);
}

// Side column: coloured label with a rule, large value, optional unit
static void homeColumn(const HomePal &p, int cx, int cy, const char *label, uint16_t col, const String &val, const char *unit) {
  tFont(&F_HEAD_M);
  tColor(col);
  tC(label, cx, cy - 25);
  cv->fillRect(cx - 38, cy - 18, 76, 2, col);
  tFont(&F_NUM_L);
  if (tWidth(val) > 92) tFont(&F_NUM_M);
  tColor(p.fg);
  tCC(val, cx, cy + 16);
  if (unit) {
    tFont(&F_HEAD);
    tColor(p.soft);
    tCC(unit, cx, cy + 52);
  }
}

// "Tue, Apr 29" (English) or "Mar, 29 abr": the first three letters of the names in lang.h (UTF-8)
static String home3(const char *s) {
  const char *e = s;
  for (int i = 0; i < 3 && *e; i++) nextCp(e);
  return String(s).substring(0, e - s);
}

static void homeFooter(const HomePal &p, int cy) {
  // battery
  const bool known = batt.ok && batt.present && batt.pct >= 0;
  const int bx = 48, by = cy - 13;
  cv->fillRect(bx + 4, by, 6, 3, p.fg);
  cv->drawRoundRect(bx, by + 3, 14, 23, 2, p.fg);
  cv->drawRoundRect(bx + 1, by + 4, 12, 21, 1, p.fg);
  if (known) {
    int h = 17 * batt.pct / 100;
    cv->fillRect(bx + 3, by + 23 - h, 8, h, batt.charging ? p.acc : (batt.pct <= 20 ? TH.bad : p.fg));
  }
  tFont(&F_HEAD);
  tColor(p.fg);
  tAt(bx + 22, cy + F_HEAD.capH / 2, known ? String(batt.pct) + "%" : String("--"));

  cv->fillRect(152, cy - 21, 2, 42, p.acc);
  cv->fillRect(256, cy - 21, 2, 42, p.acc);

  // NMEA link: bright boat when the server is connected, faded when not
  drawIcon(IC_SAIL_36, SCR_W / 2 - 18, cy - 18, srvUp ? p.fg : p.dim, 256);

  // water temperature (NMEA MTW)
  drawIcon(IC_TEMP_28, 276, cy - 14, p.fg, 256);
  tFont(&F_HEAD);
  tColor(p.fg);
  tAt(306, cy + F_HEAD.capH / 2, wtemp.ok(60000) ? String((int)lroundf(wtemp.v)) + DEG "C" : String("--"));
}

// Night: the minimum, red on black (no picture, logo, bezel or compass): time, date, wind and battery
static void homeNight(const char *hm, const char *date) {
  const int cx = SCR_W / 2;
  tFont(&F_TIME);
  tColor(TH.fg);
  tC(hm, cx, 190);
  tFont(&F_HEAD_M);
  tColor(TH.mfg);
  tCC(date, cx, 222);

  float ta = 0, ts = 0;
  const bool haveTrue = getTrue(ta, ts);
  const char *labels[3] = {"AWA", "AWS", "TWS"};
  const String values[3] = {awa.ok() ? String((int)lroundf(fabsf(awa.v))) + DEG : String("--"), fv(aws), haveTrue ? String(ts, 1) : String("--")};
  for (int i = 0; i < 3; i++) {
    const int x = cx + (i - 1) * 130;
    tFont(&F_HEAD);
    tColor(TH.mfg);
    tC(labels[i], x, 306);
    tFont(&F_NUM_C);
    if (tWidth(values[i]) > 120) tFont(&F_NUM_M);
    tColor(TH.fg);
    tCC(values[i], x, 342);
  }

  tFont(&F_HEAD);
  tColor(TH.mfg);
  tCC(batt.ok && batt.present && batt.pct >= 0 ? String(batt.pct) + "%" : String("--"), cx, 430);
}

void pageClock() {
  const HomePal p = homePal();
  const int cx = SCR_W / 2;
  if (!cfg.night) {
  homeBezel(p);   // the background is already drawn (bg.h)

  // logo: dolphin and name in the Essentialsail font, "Sail" in the brand cyan
  tFont(&F_HEAD_L);
  const int w1 = tWidth("Essential"), w2 = tWidth("Sail"), total = LOGO_SIZE + 10 + w1 + w2;
  int x = cx - total / 2;
  homeLogo(x, 18);
  x += LOGO_SIZE + 10;
  tColor(p.fg);
  tAt(x, 58, "Essential");
  tColor(TH.acc == DAY_THEME.acc ? TH.acc : p.acc);
  tAt(x + w1, 58, "Sail");

  }

  // time and date
  char hm[8] = "--:--", date[48] = "";
  if (clockValid()) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(hm, sizeof hm, "%02d:%02d", t.tm_hour, t.tm_min);
    const String day = home3(DAYS[cfg.lang][t.tm_wday]);
    String mon = home3(MONTHS[cfg.lang][t.tm_mon]);
    if (cfg.lang == L_EN) snprintf(date, sizeof date, "%s, %s %d", day.c_str(), mon.c_str(), t.tm_mday);
    else snprintf(date, sizeof date, "%s, %d %s", day.c_str(), t.tm_mday, mon.c_str());
  }
  if (cfg.night) {
    homeNight(hm, date[0] ? date : T("NO TIME"));
    drawStatusBar();
    return;
  }
  tFont(&F_TIME);
  tColor(p.fg);
  tC(hm, cx, 169);
  tFont(&F_HEAD_M);
  tColor(p.soft);
  tCC(date[0] ? date : T("NO TIME"), cx, 196);

  // wind
  const int cy = 316;
  homeCompass(p, cx, cy);
  float ta = 0, ts = 0;
  const bool haveTrue = getTrue(ta, ts);
  homeColumn(p, 56, cy, "AWA", p.acc, awa.ok() ? String((int)lroundf(fabsf(awa.v))) + DEG : String("--"), nullptr);
  homeColumn(p, SCR_W - 56, cy, "TWS", p.acc2, haveTrue ? String(ts, 1) : String("--"), "kn");

  homeFooter(p, 442);
  drawStatusBar();
}
