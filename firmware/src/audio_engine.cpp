#include "audio_engine.h"

#include <AudioFileSourceSD.h>
#include <AudioGeneratorMP3.h>
#include <AudioGeneratorWAV.h>
#include <M5Unified.h>
#include <audio_math.h>

#include "AudioOutputM5Speaker.h"
#include "storage.h"

namespace {
enum class Kind { None, Story, Announcement };

AudioOutputM5Speaker out(&M5.Speaker, 0);
AudioGeneratorMP3 mp3;
AudioGeneratorWAV wav;
AudioGenerator* gen = nullptr;
AudioFileSourceSD* src = nullptr;
Kind kind = Kind::None;
bool finished = false;
bool failed = false;
uint32_t pos = 0;
uint32_t fileSize = 0;
uint8_t volume = 0;
uint32_t startCallMs = 0;
uint32_t startDelayMs = 0;

// Size of the ID3v2 tag at the start of the file (0 if there is none).
uint32_t id3Size(AudioFileSourceSD* s) {
  uint8_t h[10];
  uint32_t got = s->read(h, 10);
  return id3TagSize(h, got);
}
}  // namespace

void AudioEngine::begin() {
  M5.Speaker.setVolume(volume);
}

void AudioEngine::closeAll() {
  // Read the position before stopping: the decoder closes the file when it stops.
  if (kind == Kind::Story && src && src->isOpen()) pos = src->getPos();
  if (gen) {
    if (gen->isRunning()) gen->stop();
    gen = nullptr;
  }
  out.stop();
  if (src) {
    delete src;
    src = nullptr;
  }
  kind = Kind::None;
}

bool AudioEngine::playStory(const std::string& id, uint32_t byteOffset) {
  closeAll();
  finished = false;
  failed = false;
  startCallMs = millis();
  startDelayMs = 0;
  std::string path = storyPath(id, "audio.mp3");
  src = new AudioFileSourceSD(path.c_str());
  if (!src->isOpen()) {
    Serial.printf("[SOUND] unreadable story: %s\n", path.c_str());
    delete src;
    src = nullptr;
    return false;
  }
  fileSize = src->getSize();
  uint32_t audioStart = id3Size(src);
  if (audioStart >= fileSize) audioStart = 0;
  uint32_t start = byteOffset > audioStart && byteOffset < fileSize ? byteOffset : audioStart;
  src->seek(start, SEEK_SET);
  pos = start;
  kind = Kind::Story;
  gen = &mp3;
  if (!mp3.begin(src, &out)) {
    Serial.printf("[SOUND] cannot decode: %s\n", path.c_str());
    closeAll();
    return false;
  }
  return true;
}

bool AudioEngine::playAnnouncement(const std::string& id) {
  closeAll();
  std::string path = storyPath(id, "announcement.wav");
  if (!SD.exists(path.c_str())) {
    M5.Speaker.tone(880, 120);
    return true;
  }
  src = new AudioFileSourceSD(path.c_str());
  if (!src->isOpen()) {
    delete src;
    src = nullptr;
    M5.Speaker.tone(880, 120);
    return true;
  }
  kind = Kind::Announcement;
  gen = &wav;
  if (!wav.begin(src, &out)) {
    closeAll();
    M5.Speaker.tone(880, 120);
  }
  return true;
}

void AudioEngine::loop() {
  if (!gen) return;
  if (gen->isRunning() && gen->loop()) {
    if (kind == Kind::Story) {
      if (!startDelayMs && out.firstSoundMs >= startCallMs && out.firstSoundMs) {
        startDelayMs = out.firstSoundMs - startCallMs;
      }
      pos = src->getPos();
    }
    return;
  }
  // End of file or read error: let what is already in the speaker finish.
  out.flush();
  bool wasStory = kind == Kind::Story;
  uint32_t endPos = (src && src->isOpen()) ? src->getPos() : pos;  // before stopping, which closes the file
  if (gen->isRunning()) gen->stop();
  gen = nullptr;
  if (src) {
    delete src;
    src = nullptr;
  }
  kind = Kind::None;
  if (wasStory) {
    if (reachedEnd(endPos, fileSize)) {
      pos = 0;
      finished = true;
    } else {
      Serial.printf("[SOUND] playback interrupted at byte %lu of %lu\n", (unsigned long)endPos,
                    (unsigned long)fileSize);
      failed = true;  // `pos` keeps the last place read correctly
    }
  }
}

void AudioEngine::pause() { closeAll(); }

void AudioEngine::stop() {
  closeAll();
  finished = false;
}

void AudioEngine::setVolume(uint8_t v) {
  if (v != volume) {
    volume = v;
    M5.Speaker.setVolume(v);
  }
}

bool AudioEngine::storyFailed() {
  bool f = failed;
  failed = false;
  return f;
}

bool AudioEngine::storyFinished() {
  bool f = finished;
  finished = false;
  return f;
}

bool AudioEngine::isPlayingStory() const { return kind == Kind::Story && gen != nullptr; }
bool AudioEngine::isBusy() const { return gen != nullptr || M5.Speaker.isPlaying(); }
uint32_t AudioEngine::position() const { return pos; }
uint32_t AudioEngine::size() const { return fileSize; }
uint32_t AudioEngine::underruns() const { return out.underruns; }
uint32_t AudioEngine::lastStartDelayMs() const { return startDelayMs; }
