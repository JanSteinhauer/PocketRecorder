#include "Storage.h"

#include <Preferences.h>
#include <SD.h>
#include <time.h>

#include <vector>

#include "Config.h"

namespace {

// Any time before 2020 means NTP never ran; fall back to sequence numbers.
constexpr time_t kMinValidEpoch = 1577836800;

bool timeIsValid() { return time(nullptr) > kMinValidEpoch; }

}  // namespace

bool Storage::begin() {
  if (!SD.begin(cfg::kPinSdCs)) return false;
  if (!SD.exists(cfg::kQueueDir)) SD.mkdir(cfg::kQueueDir);
  return true;
}

uint32_t Storage::nextSequence() {
  Preferences prefs;
  prefs.begin("recorder", false);
  const uint32_t seq = prefs.getUInt("seq", 0) + 1;
  prefs.putUInt("seq", seq);
  prefs.end();
  return seq;
}

String Storage::nextName(bool isCommand) {
  const char* prefix = isCommand ? "cmd" : "rec";
  char name[48];

  if (timeIsValid()) {
    struct tm tmNow;
    const time_t now = time(nullptr);
    localtime_r(&now, &tmNow);
    snprintf(name, sizeof(name), "%s/%s_%04d%02d%02d_%02d%02d%02d.wav",
             cfg::kQueueDir, prefix, tmNow.tm_year + 1900, tmNow.tm_mon + 1,
             tmNow.tm_mday, tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec);
  } else {
    snprintf(name, sizeof(name), "%s/%s_%06u.wav", cfg::kQueueDir, prefix,
             nextSequence());
  }
  return String(name);
}

fs::File Storage::createRecording(bool isCommand) {
  return SD.open(nextName(isCommand), FILE_WRITE);
}

uint16_t Storage::queueCount() {
  uint16_t count = 0;
  fs::File dir = SD.open(cfg::kQueueDir);
  if (!dir) return 0;
  for (fs::File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (!f.isDirectory()) ++count;
    f.close();
  }
  dir.close();
  return count;
}

void Storage::forEachQueued(std::function<bool(fs::File&)> visitor) {
  fs::File dir = SD.open(cfg::kQueueDir);
  if (!dir) return;

  // Collect paths first: deleting while iterating confuses openNextFile().
  std::vector<String> paths;
  for (fs::File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (!f.isDirectory()) paths.push_back(String(f.path()));
    f.close();
  }
  dir.close();

  for (const String& path : paths) {
    fs::File f = SD.open(path, FILE_READ);
    if (!f) continue;
    const bool uploaded = visitor(f);
    f.close();
    if (uploaded) SD.remove(path);
  }
}
