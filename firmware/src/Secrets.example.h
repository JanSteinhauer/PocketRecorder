// Copy this file to Secrets.h and fill in your values.
// Secrets.h is intentionally not committed anywhere.
#pragma once

namespace secrets {

constexpr const char* kWifiSsid     = "YOUR_WIFI_SSID";
constexpr const char* kWifiPassword = "YOUR_WIFI_PASSWORD";

// PC running the transcription server, e.g. "http://192.168.1.50:8756"
constexpr const char* kServerBaseUrl = "http://192.168.1.50:8756";

}  // namespace secrets
