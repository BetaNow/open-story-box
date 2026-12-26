#pragma once
// Anti-aliased drawing into a band of RGB565 pixels. Coordinates are those of the whole screen:
// the same drawing rendered in one go, in bands or in a small window gives the same pixels.
#include <cstdint>
#include <string>

#include "font.h"

// Mix of two colors: a = 0 (background) to 32 (color).
uint16_t blend565(uint16_t bg, uint16_t fg, int a);

class Band {
 public:
  // px: w × h pixels, placed at (x, y) on the screen.
  Band(uint16_t* px, int x, int y, int w, int h);

  // The same band, where drawing is only possible inside this rectangle.
  Band clipped(int x, int y, int w, int h) const;

  int x() const { return x_; }
  int y() const { return y_; }
  int w() const { return w_; }
  int h() const { return h_; }
  uint16_t* row(int y) const { return px_ + (y - y_) * w_; }  // screen line y, starting at x()

  void fill(uint16_t c);
  void roundRect(float x, float y, float w, float h, float r, uint16_t c, float alpha = 1);
  void ellipse(float cx, float cy, float rx, float ry, float angle, uint16_t c);
  void line(float x0, float y0, float x1, float y1, float width, uint16_t c);  // round ends
  void arc(float cx, float cy, float r, float width, float from, float to, uint16_t c);  // round ends
  // Filled polygon, widened by `round` pixels with round corners. xy: n points (x, y).
  void polygon(const float* xy, int n, float round, uint16_t c);
  // Covers the corners of a rectangle: the picture inside it looks rounded.
  void outsideRoundRect(int x, int y, int w, int h, int r, uint16_t c);
  // Text; faded over fadeL and fadeR pixels at the edges of clipped(). Returns the pen at the end.
  int text(const Font& f, int x, int baseline, const std::u16string& s, uint16_t c, int fadeL = 0, int fadeR = 0);

 private:
  template <typename Sdf>
  void shade(float x0, float y0, float x1, float y1, uint16_t c, float alpha, Sdf sdf);

  uint16_t* px_;
  int x_, y_, w_, h_;
  int cx0_, cy0_, cx1_, cy1_;  // area that may be written
  int fx0_, fx1_;              // edges asked of clipped(), before intersection: those of the fade
};
