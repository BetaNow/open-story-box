#pragma once
// Connects the ESP8266Audio decoder to the speaker driven by M5Unified
// (ES8311 codec of the Cardputer Adv). Comes from tools/wiring-test, with two measurements added:
// the number of "gaps" (the speaker had nothing left to play) and the time of the first sound.
#include <M5Unified.h>
#include <AudioOutput.h>

class AudioOutputM5Speaker : public AudioOutput {
 public:
  explicit AudioOutputM5Speaker(m5::Speaker_Class* spk, uint8_t channel = 0)
      : _spk(spk), _ch(channel) {}

  bool begin() override {
    _started = false;
    return true;
  }

  // Collects stereo samples; when the buffer is full it is sent
  // and false is returned so that the decoder offers the same sample again.
  bool ConsumeSample(int16_t sample[2]) override {
    if (_idx < kBufLen) {
      _buf[_which][_idx] = sample[0];
      _buf[_which][_idx + 1] = sample[1];
      _idx += 2;
      return true;
    }
    flush();
    return false;
  }

  void flush() override {
    if (_idx) {
      if (_started && _spk->isPlaying(_ch) == 0) underruns++;
      if (!_started) {
        _started = true;
        firstSoundMs = millis();
      }
      _spk->playRaw(_buf[_which], _idx, hertz, true, 1, _ch);
      _which = (_which + 1) % 3;  // three buffers: one fills while the others play
      _idx = 0;
    }
  }

  bool stop() override {
    _idx = 0;  // drop the current piece: stopping must be immediate
    _spk->stop(_ch);
    _started = false;
    return true;
  }

  uint32_t underruns = 0;     // times the speaker ran empty during playback
  uint32_t firstSoundMs = 0;  // millis() of the first buffer sent since begin()

 private:
  // ~46 ms of stereo at 44.1 kHz per buffer: two buffers ahead (~90 ms) cover saving the positions
  // to the card and the page's small transfers (with 17 ms the sound had small gaps).
  static constexpr size_t kBufLen = 4096;
  m5::Speaker_Class* _spk;
  uint8_t _ch;
  int16_t _buf[3][kBufLen];
  size_t _idx = 0;
  uint8_t _which = 0;
  bool _started = false;
};
