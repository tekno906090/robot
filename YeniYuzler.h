// YeniYuzler.h - robot için animasyonlu OLED yüzleri (128x64 ve 320x240)
// Resim dosyası yok: hepsi kodla çiziliyor. Adafruit_GFX tabanlı her ekranda çalışır.
// 2.8" renkli ekran: sona true ekle, her yüz kendi rengini alır (kalp kırmızı, yıldız sarı...).
// Kullanım: yyCiz(oled, 0, 0, 128, 64, YY_KALP, millis(), 0, 0, 0, SH110X_WHITE, SH110X_BLACK);
#pragma once
#include <Arduino.h>
#include <math.h>

enum YeniYuz : uint8_t {
  YY_NESELI, YY_GULME, YY_KALP, YY_YILDIZ, YY_SASKIN, YY_KIZGIN, YY_UZGUN, YY_AGLAMA,
  YY_MERAKLI, YY_GOZKIRP, YY_BAKINMA, YY_UYKULU, YY_KEDI, YY_NAKAVT, YY_SAYI
};

// Renkli ekran paleti (RGB565), YeniYuz sırasıyla
static const uint16_t YY_RENK[YY_SAYI] = {
  0x07FF, 0xFFE0, 0xF9A9, 0xFEA0, 0xFFFF, 0xFA20, 0x5D7F, 0x5D7F,
  0xAFE5, 0x07FF, 0x07FF, 0xB47F, 0x9FE6, 0xC618 };

template <class G> struct YYCizer {
  G& g; float s, ox, oy; uint16_t on, bg, ag;
  int X(float x) { return lroundf(ox + x * s); }
  int Y(float y) { return lroundf(oy + y * s); }
  // Dolu elips
  void elips(float cx, float cy, float rx, float ry, uint16_t c) {
    if (rx <= 0 || ry <= 0) return;
    int y0 = Y(cy - ry), y1 = Y(cy + ry);
    for (int y = y0; y <= y1; y++) {
      float d = ((y - oy) / s - cy) / ry, k = 1 - d * d;
      if (k <= 0) continue;
      float w = rx * sqrtf(k);
      int a = X(cx - w), b = X(cx + w);
      g.drawFastHLine(a, y, b - a + 1, c);
    }
  }
  void kalin(float x0, float y0, float x1, float y1, float k, uint16_t c) {
    int n = max(1, (int)(max(fabsf(x1 - x0), fabsf(y1 - y0)) * s)), t = max(1, (int)lroundf(k * s));
    for (int i = 0; i <= n; i++) {
      float u = (float)i / n;
      g.fillRect(X(x0 + (x1 - x0) * u) - t / 2, Y(y0 + (y1 - y0) * u) - t / 2, t, t, c);
    }
  }
  void ucgen(float a, float b, float c, float d, float e, float f, uint16_t r) {
    g.fillTriangle(X(a), Y(b), X(c), Y(d), X(e), Y(f), r);
  }
  // egri > 0 gülümseme, < 0 üzgün
  void agiz(float cx, float cy, float yari, float egri, float k = 2) {
    float ox0 = cx - yari, oy0 = cy;
    for (int i = 1; i <= 14; i++) {
      float u = i / 7.0f - 1, x = cx + yari * u, y = cy + egri * (1 - u * u);
      kalin(ox0, oy0, x, y, k, ag); ox0 = x; oy0 = y;
    }
  }
  // Yuvarlak göz + göz bebeği + parıltı; ac: 0 kapalı, 1 açık
  void goz(float cx, float cy, float r, float bx, float by, float ac = 1, float bebek = 5.5f) {
    if (ac < .12f) { kalin(cx - r, cy, cx + r, cy, 2, on); return; }
    elips(cx, cy, r, r * ac, on);
    float br = min(bebek, r * ac * .8f);
    elips(cx + bx, cy + by * ac, br, br, bg);
    elips(cx + bx - br * .35f, cy + by * ac - br * .4f, br * .28f, br * .28f, on);
  }
  void kalp(float cx, float cy, float b) {
    int y0 = Y(cy - b), y1 = Y(cy + b);
    for (int y = y0; y <= y1; y++) {
      float v = -((y - oy) / s - cy) / b * 1.15f + .12f; int bas = 0; bool ic = false;
      for (int x = X(cx - b * 1.15f); x <= X(cx + b * 1.15f) + 1; x++) {
        float u = ((x - ox) / s - cx) / b * 1.12f, q = u * u + v * v - 1;
        bool d = q * q * q - u * u * v * v * v <= 0;
        if (d && !ic) { bas = x; ic = true; }
        if (!d && ic) { g.drawFastHLine(bas, y, x - bas, on); ic = false; }
      }
    }
  }
  void yildiz(float cx, float cy, float r, float aci) {
    float px = 0, py = 0;
    for (int i = 0; i <= 10; i++) {
      float a = aci - 1.5708f + i * .62832f, q = (i & 1) ? r * .45f : r;
      float x = cx + q * cosf(a), y = cy + q * sinf(a);
      if (i) kalin(px, py, x, y, 1.6f, on);
      px = x; py = y;
    }
    elips(cx, cy, r * .24f, r * .24f, on);
  }
};

// x,y,w,h: yüzün sığacağı alan. konusma: 0..1 ağız açıklığı (ses gücü).
// bakX, bakY: -1..1 bakış yönü. renk/zemin: ekranın iki rengi. Zemini çağıran temizler.
template <class G>
void yyCiz(G& g, int x, int y, int w, int h, uint8_t yuz, uint32_t ms, float konusma,
           float bakX, float bakY, uint16_t renk, uint16_t zemin, bool renkli = false) {
  if (renkli) renk = YY_RENK[yuz < YY_SAYI ? yuz : 0];
  const uint16_t agz = renkli ? 0xFBB2 : renk, su = renkli ? 0x3DFF : renk;
  float s = min(w / 128.0f, h / 64.0f);
  YYCizer<G> c{g, s, x + (w - 128 * s) / 2, y + (h - 64 * s) / 2, renk, zemin, agz};
  const float L = 32, R = 96, E = 27; float t = (ms % 3600000UL) / 1000.0f;
  bakX = constrain(bakX, -1.0f, 1.0f); bakY = constrain(bakY, -1.0f, 1.0f);
  konusma = constrain(konusma, 0.0f, 1.0f);
  // Doğal göz kırpma: 3,7 saniyede bir
  float kt = fmodf(t, 3.7f) - 3.45f, ac = kt > 0 ? fabsf(kt - .125f) / .125f : 1;
  float bx = bakX * 7, by = bakY * 6, egri = 5, ay = 52, yari = 13;
  switch (yuz) {
    default:
    case YY_NESELI:
      c.goz(L, E, 16, bx, by, ac); c.goz(R, E, 16, bx, by, ac);
      c.kalin(L - 11, 7 , L + 11, 6, 2, renk); c.kalin(R - 11, 6, R + 11, 7, 2, renk);
      break;
    case YY_GULME: {                                 // kapalı gülen gözler zıplar
      float z = 2.5f * fabsf(sinf(t * 9));
      for (int k = -1; k <= 1; k += 2) {
        float cx = 64 + 32 * k;
        c.elips(cx, E - z + 4, 16, 16, renk); c.elips(cx, E - z + 10, 15, 14, zemin);
      }
      if (konusma < .35f) konusma = .35f + .3f * fabsf(sinf(t * 9));
      break; }
    case YY_KALP: {                                  // kalp atışı
      float a = fmodf(t, .9f), b = 15 + 2.5f * (expf(-a * 9) + .7f * expf(-fabsf(a - .25f) * 14));
      c.kalp(L, E, b); c.kalp(R, E, b); egri = 6; break; }
    case YY_YILDIZ: {
      float r = 15 + 2 * sinf(t * 7), a = .28f * sinf(t * 3.5f);
      c.yildiz(L, E, r, a); c.yildiz(R, E, r, -a); egri = 7; yari = 15; break; }
    case YY_SASKIN: {
      float r = 16.5f + 1.2f * sinf(t * 12);
      c.goz(L, E + 1, r, 0, 0, 1, 3.5f); c.goz(R, E + 1, r, 0, 0, 1, 3.5f);
      c.kalin(L - 10, 5, L + 10, 3, 2, renk); c.kalin(R - 10, 3, R + 10, 5, 2, renk);
      float m = 4 + 3 * konusma; c.elips(64, 54, m, m + 1.5f, agz); c.elips(64, 54, m - 2, m - .5f, zemin);
      return; }
    case YY_KIZGIN: {
      float q = .8f * sinf(t * 38);
      c.goz(L + q, E + 2, 16, bx + 2, by + 3, 1); c.goz(R + q, E + 2, 16, bx - 2, by + 3, 1);
      c.ucgen(L - 19, E - 16, L + 19, E - 16, L + 19, E + 1, zemin);
      c.ucgen(R + 19, E - 16, R - 19, E - 16, R - 19, E + 1, zemin);
      c.kalin(L - 15 + q, 6, L + 15 + q, 17, 3, renk); c.kalin(R + 15 + q, 6, R - 15 + q, 17, 3, renk);
      egri = -5; ay = 57; break; }
    case YY_UZGUN: case YY_AGLAMA: {
      c.goz(L, E + 2, 16, bx, by + 4, ac); c.goz(R, E + 2, 16, bx, by + 4, ac);
      c.ucgen(L + 19, E - 16, L - 19, E - 16, L - 19, E + 1, zemin);
      c.ucgen(R - 19, E - 16, R + 19, E - 16, R + 19, E + 1, zemin);
      c.kalin(L - 14, 15, L + 14, 5, 2, renk); c.kalin(R + 14, 15, R - 14, 5, 2, renk);
      if (yuz == YY_AGLAMA) for (int i = 0; i < 4; i++) {   // damlalar
        float u = fmodf(t * 1.1f + i * .5f, 1.0f), cx = (i & 1) ? R + 8 : L - 8, cy = 47 + u * 15;
        c.elips(cx, cy, 2.6f, 2.6f, su); c.ucgen(cx - 2, cy - 1, cx + 2, cy - 1, cx, cy - 6, su);
      }
      egri = -5; ay = 57; break; }
    case YY_MERAKLI: {
      float k = 1.5f * sinf(t * 3);
      c.goz(L, E + 2, 12, bx, by - 2, ac, 4.5f); c.goz(R, E, 17, bx, by - 2, ac);
      c.kalin(L - 11, 11, L + 11, 12, 2, renk); c.kalin(R - 12, 6 + k, R + 12, 2 + k, 2, renk);
      egri = 0; yari = 8; break; }
    case YY_GOZKIRP: {
      float a = fmodf(t, 1.8f), o = a > 1.0f && a < 1.45f ? 0 : 1;
      c.goz(L, E, 16, bx, by, 1);
      if (o) c.goz(R, E, 16, bx, by, 1);
      else { c.elips(R, E + 3, 16, 9, renk); c.elips(R, E + 7, 16, 9, zemin); }
      c.kalin(L - 11, 7, L + 11, 5, 2, renk); c.kalin(R - 11, o ? 5 : 12, R + 11, o ? 7 : 14, 2, renk);
      egri = 7; break; }
    case YY_BAKINMA: {                               // sağa sola bakar
      static const int8_t yol[6][2] = {{-8, 0}, {-8, 0}, {8, 0}, {8, -4}, {0, -6}, {0, 4}};
      float q = t / .8f; int i = (int)q % 6, j = (i + 1) % 6; float u = q - (int)q;
      u = u < .75f ? 0 : (u - .75f) * 4;
      float px = yol[i][0] + (yol[j][0] - yol[i][0]) * u, py = yol[i][1] + (yol[j][1] - yol[i][1]) * u;
      c.goz(L, E, 16, px, py, ac); c.goz(R, E, 16, px, py, ac); egri = 3; yari = 9; break; }
    case YY_UYKULU: {                                // yarı kapalı gözler ve Z harfleri
      float a = .5f + .5f * sinf(t * 1.3f), kap = E - 1 + 9 * a;
      for (int k = -1; k <= 1; k += 2) {
        float cx = 64 + 32 * k;
        c.goz(cx, E + 2, 15, 0, 5, 1);
        g.fillRect(c.X(cx - 17), c.Y(8), (int)(34 * s) + 1, c.Y(kap) - c.Y(8), zemin);
        c.kalin(cx - 15, kap, cx + 15, kap, 2, renk);
      }
      for (int i = 0; i < 2; i++) {
        float u = fmodf(t * .4f + i * .5f, 1.0f), z = 2 + 3 * u, zx = 58 + 12 * u, zy = 26 - 20 * u;
        c.kalin(zx - z, zy - z, zx + z, zy - z, 1, renk); c.kalin(zx + z, zy - z, zx - z, zy + z, 1, renk);
        c.kalin(zx - z, zy + z, zx + z, zy + z, 1, renk);
      }
      egri = 2; yari = 6; break; }
    case YY_KEDI: {                                  // elips göz, dik ince bebek
      float yy = 12 * ac, px = bx + 5 * sinf(t * 1.2f);
      for (int k = -1; k <= 1; k += 2) {
        float cx = 64 + 32 * k;
        if (yy < 2) { c.kalin(cx - 18, E, cx + 18, E, 2, renk); continue; }
        c.elips(cx, E, 19, yy, renk); c.elips(cx + px, E, 1.6f + .8f * sinf(t * 2), yy * .8f, zemin);
      }
      if (konusma < .15f) { c.agiz(59, 51, 5, 4); c.agiz(69, 51, 5, 4); return; }
      break; }
    case YY_NAKAVT: {
      float a = .12f * sinf(t * 5), k = 11;
      for (int i = -1; i <= 1; i += 2) {
        float cx = 64 + 32 * i, p = k * cosf(.785f + a), q = k * sinf(.785f + a);
        c.kalin(cx - p, E - q, cx + p, E + q, 2.5f, renk); c.kalin(cx + q, E - p, cx - q, E + p, 2.5f, renk);
      }
      egri = 0; break; }
  }
  if (konusma > .12f) {                              // konuşan ağız
    float mw = 9 + 3 * konusma, mh = 2 + 6 * konusma;
    c.elips(64, 54, mw, mh, agz); if (mh > 4) c.elips(64, 54, mw - 2, mh - 2, zemin);
  } else c.agiz(64, ay, yari, egri);
}
