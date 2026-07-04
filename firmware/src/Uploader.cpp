#include "Uploader.h"

#include <HTTPClient.h>
#include <WiFi.h>

#include "Config.h"
#include "Secrets.h"

bool Uploader::connectWifi(Ui& ui) {
  if (WiFi.status() == WL_CONNECTED) return true;

  ui.showMessage("WiFi", "connecting...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(secrets::kWifiSsid, secrets::kWifiPassword);

  const uint32_t deadline = millis() + cfg::kWifiTimeoutMs;
  while (WiFi.status() != WL_CONNECTED && millis() < deadline) delay(100);

  if (WiFi.status() != WL_CONNECTED) return false;

  // Sync the clock so recordings get real timestamps in their names.
  configTime(0, 0, "pool.ntp.org");
  return true;
}

bool Uploader::uploadFile(fs::File& file) {
  HTTPClient http;
  http.setTimeout(cfg::kHttpTimeoutMs);

  const String url = String(secrets::kServerBaseUrl) + cfg::kUploadPath;
  if (!http.begin(url)) return false;

  // Just the file name, not the full "/queue/..." path.
  String name = String(file.name());
  const int slash = name.lastIndexOf('/');
  if (slash >= 0) name = name.substring(slash + 1);

  http.addHeader("Content-Type", "audio/wav");
  http.addHeader("X-Filename", name);

  const int status = http.sendRequest("POST", &file, file.size());
  http.end();
  return status == 200;
}

SyncResult Uploader::syncAll(Storage& storage, Ui& ui) {
  SyncResult result;

  result.wifiOk = connectWifi(ui);
  if (!result.wifiOk) {
    WiFi.mode(WIFI_OFF);
    return result;
  }

  const uint16_t total = storage.queueCount();
  uint16_t index = 0;
  storage.forEachQueued([&](fs::File& file) {
    ui.showSyncing(++index, total);
    const bool ok = uploadFile(file);
    ok ? ++result.uploaded : ++result.failed;
    return ok;
  });

  WiFi.mode(WIFI_OFF);
  return result;
}
