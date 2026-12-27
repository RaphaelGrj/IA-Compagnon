// Studio Compagnon — © 2026 RaphaelGrj - R-Bot. Tous droits réservés (voir LICENSE.md).
// Animation de démarrage « Porthole Pal » : le hublot apparaît au centre, glisse à gauche et le nom en sort.
// La même animation est dans studio/index.html (splashDraw) : garder les deux identiques.
#pragma once
#include <math.h>
#include <string.h>
#include "splash_data.h"

#define SPLASH_MS 2800

static inline float splashStep(float ms, float from, float to) { float p = (ms - from) / (to - from); return p < 0 ? 0 : p > 1 ? 1 : p; }

static inline void splashPixel(uint16_t *p, int r, int g, int b, int a) {   // a : 0 à 255
  if (a <= 0) return;
  int br = (*p >> 11) << 3, bg = ((*p >> 5) & 63) << 2, bb = (*p & 31) << 3;
  if (a < 255) { r = br + (r - br) * a / 255; g = bg + (g - bg) * a / 255; b = bb + (b - bb) * a / 255; }
  *p = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static inline void splashMask(uint16_t *fb, int side, const uint8_t *mask, int w, int h, int left, int top, int clip, int alpha) {
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      if (left + x >= clip && left + x >= 0 && left + x < side)
        splashPixel(fb + (top + y) * side + left + x, 255, 255, 255, mask[y * w + x] * alpha / 255);
}

static inline void splashDisc(uint16_t *fb, int side, float cx, float cy, float radius, int r, int g, int b) {
  if (radius <= 0) return;
  for (int y = (int)(cy - radius) - 1; y <= (int)(cy + radius) + 1; y++)
    for (int x = (int)(cx - radius) - 1; x <= (int)(cx + radius) + 1; x++) {
      float cover = radius - hypotf(x + 0.5f - cx, y + 0.5f - cy) + 0.5f;
      if (cover > 0) splashPixel(fb + y * side + x, r, g, b, cover >= 1 ? 255 : (int)(cover * 255));
    }
}

// fb : image carrée side × side en RGB565 ; ms : temps depuis le début
static inline void splashDraw(uint16_t *fb, int side, float ms) {
  const float R = 40, GAP = 16, mid = side / 2.0f;
  memset(fb, 0, (size_t)side * side * 2);
  float end = (side - (2 * R + GAP + SPLASH_NAME_W)) / 2 + R;               // centre du hublot à la fin
  float t = splashStep(ms, 0, 380), pop = 1 + 2.7f * powf(t - 1, 3) + 1.7f * powf(t - 1, 2);   // petit rebond
  float s = splashStep(ms, 550, 1350), p = s < 0.5f ? 4 * s * s * s : 1 - powf(-2 * s + 2, 3) / 2;
  float cx = mid + (end - mid) * p;
  int left = (int)lroundf(end + R + GAP - (1 - p) * (SPLASH_NAME_W + GAP + R));
  if (p > 0) splashMask(fb, side, SPLASH_NAME, SPLASH_NAME_W, SPLASH_NAME_H, left, (int)mid - SPLASH_NAME_H / 2 + 3, (int)lroundf(cx), 255);
  splashDisc(fb, side, cx, mid, R * pop, 255, 122, 31);
  splashDisc(fb, side, cx, mid, 0.59f * R * pop, 255, 255, 255);
  splashDisc(fb, side, cx, mid, 0.47f * R * pop, 38, 41, 50);
  splashMask(fb, side, SPLASH_COPY, SPLASH_COPY_W, SPLASH_COPY_H, (side - SPLASH_COPY_W) / 2, side - 82, 0, (int)(170 * splashStep(ms, 1350, 1800)));
}
