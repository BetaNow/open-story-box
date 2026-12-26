#pragma once
// Playback of stories (MP3) and announcements (WAV) from the SD card.
#include <cstdint>
#include <string>

class AudioEngine {
 public:
  void begin();
  void loop();  // call as often as possible

  // MP3; ID3 tags (title, cover art sometimes several MB) are skipped in one jump.
  // byteOffset > 0: resume at that byte (the decoder resyncs on the next frame).
  // Stops whatever is playing first (● during an announcement cuts it and starts the story).
  bool playStory(const std::string& id, uint32_t byteOffset);
  // WAV; without announcement.wav, a short beep. Stops whatever is playing first.
  bool playAnnouncement(const std::string& id);

  void pause();  // stops playback and keeps position()
  void stop();
  void setVolume(uint8_t v);  // 0..255

  bool storyFinished();  // true only once, when the story reaches the end
  bool storyFailed();    // true only once: playback stopped by an error, position kept
  bool isPlayingStory() const;
  bool isBusy() const;   // a story or an announcement is playing
  uint32_t position() const;  // byte of the current file (or of the last story stopped)
  uint32_t size() const;      // size of the current file
  uint32_t underruns() const;
  uint32_t lastStartDelayMs() const;  // time between playStory() and the first sound

 private:
  void closeAll();
};
