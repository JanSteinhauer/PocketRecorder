// Storage.h — SD card handling: file naming, upload queue.
#pragma once

#include <Arduino.h>
#include <FS.h>

#include <functional>

class Storage {
 public:
  bool begin();

  // Create and open the next recording file. Command clips get a
  // "cmd_" prefix so the server routes them differently.
  fs::File createRecording(bool isCommand);

  uint16_t queueCount();

  // Visit every queued file. Visitor returns true if the file was
  // uploaded successfully and should be deleted.
  void forEachQueued(std::function<bool(fs::File&)> visitor);

 private:
  String nextName(bool isCommand);
  uint32_t nextSequence();
};
