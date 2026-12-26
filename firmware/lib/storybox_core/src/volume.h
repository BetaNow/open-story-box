#pragma once
// Volume knob -> speaker volume (0..255), capped from the page and smoothed.
#include <cstdint>

class VolumeMapper {
 public:
  static constexpr int RAW_MIN = 100;          // below: silence
  static constexpr int RAW_MAX = 3400;         // above: the cap
  // Knob unplugged: with the internal pull-up the pin reads the maximum (4095).
  // Measured on the box: full volume = 3800 to 3944, hence a threshold above that.
  static constexpr int RAW_IMPLAUSIBLE = 4050;
  // At startup one implausible reading is enough; afterwards that many in a row are needed
  // (a single spike at full volume must not lower the sound).
  static constexpr int IMPLAUSIBLE_RUN = 10;
  static constexpr float ALPHA = 0.25f;        // exponential smoothing
  static constexpr float UNPLUGGED_FRACTION = 0.30f;

  // reversed: the knob is mounted the other way round.
  explicit VolumeMapper(uint8_t maxPct, bool reversed = false) : reversed_(reversed) { setMaxPct(maxPct); }
  void setMaxPct(uint8_t maxPct);
  void setReversed(bool reversed) { reversed_ = reversed; }  // the sound then glides to its new level
  uint8_t update(int raw);  // returns the volume 0..255
  float knob() const { return knob_; }  // knob position, 0..1; -1: unplugged or not read yet

 private:
  bool reversed_;
  float cap_ = 0;
  float smooth_ = 0;
  float knob_ = -1;
  bool started_ = false;
  bool plausibleSeen_ = false;
  int implausibleRun_ = 0;
};
