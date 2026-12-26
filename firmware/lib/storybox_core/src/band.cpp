#include "band.h"

#include <algorithm>
#include <cmath>

uint16_t blend565(uint16_t bg, uint16_t fg, int a) {
  constexpr uint32_t MASK = 0x07E0F81F;  // green in the upper half, red and blue in the lower one
  uint32_t b = (bg | (uint32_t)bg << 16) & MASK, f = (fg | (uint32_t)fg << 16) & MASK;
  uint32_t r = (((f - b) * (uint32_t)a >> 5) + b) & MASK;
  return (uint16_t)(r | r >> 16);
}

Band::Band(uint16_t* px, int x, int y, int w, int h)
    : px_(px), x_(x), y_(y), w_(w), h_(h), cx0_(x), cy0_(y), cx1_(x + w), cy1_(y + h), fx0_(x), fx1_(x + w) {}

Band Band::clipped(int x, int y, int w, int h) const {
  Band b = *this;
  b.cx0_ = std::max(cx0_, x);
  b.cy0_ = std::max(cy0_, y);
  b.cx1_ = std::min(cx1_, x + w);
  b.cy1_ = std::min(cy1_, y + h);
  b.fx0_ = x;
  b.fx1_ = x + w;
  return b;
}

void Band::fill(uint16_t c) {
  for (int y = cy0_; y < cy1_; y++) {
    uint16_t* p = row(y) - x_;
    for (int x = cx0_; x < cx1_; x++) p[x] = c;
  }
}

// Fills a shape given by its signed distance (negative inside), evaluated at pixel centers.
template <typename Sdf>
void Band::shade(float x0, float y0, float x1, float y1, uint16_t c, float alpha, Sdf sdf) {
  int ix0 = std::max(cx0_, (int)std::floor(x0 - 1)), ix1 = std::min(cx1_, (int)std::ceil(x1 + 1));
  int iy0 = std::max(cy0_, (int)std::floor(y0 - 1)), iy1 = std::min(cy1_, (int)std::ceil(y1 + 1));
  for (int y = iy0; y < iy1; y++) {
    uint16_t* p = row(y) - x_;
    for (int x = ix0; x < ix1; x++) {
      float cover = 0.5f - sdf(x + 0.5f, y + 0.5f);
      if (cover <= 0) continue;
      int a = (int)((cover < 1 ? cover : 1) * alpha * 32 + 0.5f);
      p[x] = a >= 32 ? c : blend565(p[x], c, a);
    }
  }
}

static float roundRectSdf(float px, float py, float cx, float cy, float hw, float hh, float r) {
  float qx = std::fabs(px - cx) - (hw - r), qy = std::fabs(py - cy) - (hh - r);
  if (qx > 0 && qy > 0) return std::sqrt(qx * qx + qy * qy) - r;
  return std::max(qx, qy) - r;
}

static float segmentSdf(float px, float py, float x0, float y0, float x1, float y1) {
  float dx = x1 - x0, dy = y1 - y0, ax = px - x0, ay = py - y0;
  float len2 = dx * dx + dy * dy;
  float t = len2 > 0 ? std::min(1.f, std::max(0.f, (ax * dx + ay * dy) / len2)) : 0;
  ax -= dx * t;
  ay -= dy * t;
  return std::sqrt(ax * ax + ay * ay);
}

void Band::roundRect(float x, float y, float w, float h, float r, uint16_t c, float alpha) {
  if (w <= 0 || h <= 0) return;
  r = std::min(r, std::min(w, h) / 2);
  float hw = w / 2, hh = h / 2, cx = x + hw, cy = y + hh;
  shade(x, y, x + w, y + h, c, alpha, [=](float px, float py) { return roundRectSdf(px, py, cx, cy, hw, hh, r); });
}

void Band::outsideRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
  float hw = w / 2.f, hh = h / 2.f, cx = x + hw, cy = y + hh;
  Band b = clipped(x, y, w, h);
  for (int top : {y, y + h - r})  // only the corner rows can change
    b.clipped(x, top, w, r).shade(x, y, x + w, y + h, c, 1,
                                  [=](float px, float py) { return -roundRectSdf(px, py, cx, cy, hw, hh, r); });
}

void Band::ellipse(float cx, float cy, float rx, float ry, float angle, uint16_t c) {
  float s = std::sin(angle), k = std::cos(angle), m = std::max(rx, ry);
  shade(cx - m, cy - m, cx + m, cy + m, c, 1, [=](float px, float py) {
    float dx = px - cx, dy = py - cy;
    float u = (dx * k + dy * s) / rx, v = (dy * k - dx * s) / ry;
    float f = std::sqrt(u * u + v * v);
    if (f < 0.5f) return -1.f;  // far from the edge
    float g = std::sqrt(u * u / (rx * rx) + v * v / (ry * ry));
    return f * (f - 1) / g;
  });
}

void Band::line(float x0, float y0, float x1, float y1, float width, uint16_t c) {
  float r = width / 2;
  shade(std::min(x0, x1) - r, std::min(y0, y1) - r, std::max(x0, x1) + r, std::max(y0, y1) + r, c, 1,
        [=](float px, float py) { return segmentSdf(px, py, x0, y0, x1, y1) - r; });
}

void Band::arc(float cx, float cy, float r, float width, float from, float to, uint16_t c) {
  float half = std::min((to - from) / 2, 3.14159265f), mid = from + half;
  float cm = std::cos(mid), sm = std::sin(mid), ch = std::cos(half), sh = std::sin(half);
  float hw = width / 2, m = r + hw, inner = std::max(0.f, r - hw - 1), outer = m + 1;
  shade(cx - m, cy - m, cx + m, cy + m, c, 1, [=](float px, float py) {
    float dx = px - cx, dy = py - cy, d2 = dx * dx + dy * dy;
    if (d2 < inner * inner || d2 > outer * outer) return 1.f;
    float u = dx * cm + dy * sm, v = std::fabs(dy * cm - dx * sm);  // the arc becomes symmetric around u
    if (sh * u - ch * v >= 0) return std::fabs(std::sqrt(d2) - r) - hw;
    float ex = u - ch * r, ey = v - sh * r;
    return std::sqrt(ex * ex + ey * ey) - hw;
  });
}

void Band::polygon(const float* xy, int n, float round, uint16_t c) {
  float x0 = xy[0], x1 = xy[0], y0 = xy[1], y1 = xy[1];
  for (int i = 1; i < n; i++) {
    x0 = std::min(x0, xy[2 * i]);
    x1 = std::max(x1, xy[2 * i]);
    y0 = std::min(y0, xy[2 * i + 1]);
    y1 = std::max(y1, xy[2 * i + 1]);
  }
  shade(x0 - round, y0 - round, x1 + round, y1 + round, c, 1, [=](float px, float py) {
    float d = 1e9f;
    bool in = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
      float xi = xy[2 * i], yi = xy[2 * i + 1], xj = xy[2 * j], yj = xy[2 * j + 1];
      d = std::min(d, segmentSdf(px, py, xi, yi, xj, yj));
      if ((yi > py) != (yj > py) && px < (xj - xi) * (py - yi) / (yj - yi) + xi) in = !in;
    }
    return (in ? -d : d) - round;
  });
}

int Band::text(const Font& f, int x, int baseline, const std::u16string& s, uint16_t c, int fadeL, int fadeR) {
  int pen16 = x * 16;
  for (char16_t ch : s) {
    const Glyph* g = f.find(ch);
    if (!g) continue;
    int gx = ((pen16 + 8) >> 4) + g->left, gy = baseline - g->top;
    pen16 += g->advance16;
    int x0 = std::max(cx0_, gx), x1 = std::min(cx1_, gx + g->w);
    int y0 = std::max(cy0_, gy), y1 = std::min(cy1_, gy + g->h);
    for (int y = y0; y < y1; y++) {
      uint16_t* p = row(y) - x_;
      for (int px = x0; px < x1; px++) {
        uint32_t i = (uint32_t)((y - gy) * g->w + px - gx);
        uint8_t two = f.alpha[g->offset + i / 2];
        int a = i & 1 ? two & 15 : two >> 4;
        if (!a) continue;
        a = (a * 32 + 7) / 15;
        if (px - fx0_ < fadeL) a = a * (2 * (px - fx0_) + 1) / (2 * fadeL);
        if (fx1_ - 1 - px < fadeR) a = a * (2 * (fx1_ - 1 - px) + 1) / (2 * fadeR);
        p[px] = blend565(p[px], c, a);
      }
    }
  }
  return (pen16 + 8) >> 4;
}
