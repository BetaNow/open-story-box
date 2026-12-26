#pragma once
// Resuming stories (/positions.json): how far each story has got, in bytes of the MP3.
// Format: {"_current":1,"a1b2c3d4":52340,...}; "_current" = story shown at the last save
// (absent: -1).
#include <cstdint>
#include <map>
#include <string>

class Positions {
 public:
  static constexpr uint32_t SAVE_EVERY_MS = 10000;

  uint32_t get(const std::string& id) const;  // 0 if unknown
  void set(const std::string& id, uint32_t byteOffset, uint32_t nowMs);
  void reset(const std::string& id, uint32_t nowMs);   // back to 0
  void forget(const std::string& id, uint32_t nowMs);  // story deleted

  // Modified, and at least SAVE_EVERY_MS since the last save.
  bool shouldSave(uint32_t nowMs) const;
  bool dirty() const { return dirty_; }
  void markSaved(uint32_t nowMs);

  std::string toJson() const;
  bool fromJson(const std::string& json);  // invalid JSON: everything empty, false

  void setCurrent(int index, uint32_t nowMs);
  int current() const { return current_; }

  // Story shown, by its id (key "_currentId"): stays right when stories are deleted or
  // reordered. Empty if unknown (old files: current()).
  void setCurrentId(const std::string& id, uint32_t nowMs);
  const std::string& currentId() const { return currentId_; }

 private:
  std::map<std::string, uint32_t> pos_;
  int current_ = -1;
  std::string currentId_;
  bool dirty_ = false;
  uint32_t lastSaveMs_ = 0;
};
