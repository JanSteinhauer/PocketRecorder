// Uploader.h — WiFi connection and HTTP upload of the queue.
#pragma once

#include <Arduino.h>

#include "Storage.h"
#include "Ui.h"

struct SyncResult {
  bool wifiOk = false;
  uint16_t uploaded = 0;
  uint16_t failed = 0;
};

class Uploader {
 public:
  // Connects to WiFi, syncs NTP time, uploads everything in the queue,
  // then disconnects (WiFi off saves a lot of battery).
  SyncResult syncAll(Storage& storage, Ui& ui);

 private:
  bool connectWifi(Ui& ui);
  bool uploadFile(fs::File& file);
};
