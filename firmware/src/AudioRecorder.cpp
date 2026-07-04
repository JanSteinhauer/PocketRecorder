#include "AudioRecorder.h"

#include <driver/i2s.h>

#include "Config.h"

namespace {

constexpr i2s_port_t kPort = I2S_NUM_0;
constexpr size_t kWavHeaderSize = 44;

// INMP441 delivers 24-bit samples left-aligned in 32-bit frames.
// Shifting by 11 (instead of 16) adds ~30 dB gain, which suits a
// pocket recorder held near the mouth.
int16_t toPcm16(int32_t raw) {
  int32_t v = raw >> 11;
  if (v > INT16_MAX) v = INT16_MAX;
  if (v < INT16_MIN) v = INT16_MIN;
  return static_cast<int16_t>(v);
}

}  // namespace

bool AudioRecorder::begin() {
  i2s_config_t config = {};
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  config.sample_rate = cfg::kSampleRate;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  config.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  config.dma_buf_count = 8;
  config.dma_buf_len = 256;

  if (i2s_driver_install(kPort, &config, 0, nullptr) != ESP_OK) return false;

  i2s_pin_config_t pins = {};
  pins.bck_io_num = cfg::kPinI2sSck;
  pins.ws_io_num = cfg::kPinI2sWs;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = cfg::kPinI2sSd;
  return i2s_set_pin(kPort, &pins) == ESP_OK;
}

bool AudioRecorder::start(fs::File file) {
  if (recording_ || !file) return false;
  file_ = file;
  dataBytes_ = 0;
  peakLevel_ = 0;

  writeWavHeader(0);  // placeholder, patched in stop()
  i2s_zero_dma_buffer(kPort);
  startMs_ = millis();
  recording_ = true;
  return true;
}

bool AudioRecorder::process() {
  if (!recording_) return true;

  static int32_t raw[cfg::kI2sReadSamples];
  static int16_t pcm[cfg::kI2sReadSamples];

  size_t bytesRead = 0;
  i2s_read(kPort, raw, sizeof(raw), &bytesRead, pdMS_TO_TICKS(100));
  const size_t samples = bytesRead / sizeof(int32_t);
  if (samples == 0) return true;

  int16_t peak = 0;
  for (size_t i = 0; i < samples; ++i) {
    pcm[i] = toPcm16(raw[i]);
    const int16_t mag = pcm[i] < 0 ? -pcm[i] : pcm[i];
    if (mag > peak) peak = mag;
  }
  peakLevel_ = static_cast<uint8_t>((static_cast<uint32_t>(peak) * 100) / 32768);

  const size_t toWrite = samples * sizeof(int16_t);
  if (file_.write(reinterpret_cast<uint8_t*>(pcm), toWrite) != toWrite) {
    stop();
    return false;
  }
  dataBytes_ += toWrite;
  return true;
}

uint32_t AudioRecorder::stop() {
  if (!recording_) return 0;
  recording_ = false;

  file_.seek(0);
  writeWavHeader(dataBytes_);
  file_.close();
  return millis() - startMs_;
}

uint32_t AudioRecorder::elapsedMs() const {
  return recording_ ? millis() - startMs_ : 0;
}

void AudioRecorder::writeWavHeader(uint32_t dataBytes) {
  const uint32_t byteRate = cfg::kSampleRate * cfg::kBitsPerSample / 8;
  const uint16_t blockAlign = cfg::kBitsPerSample / 8;
  const uint32_t riffSize = 36 + dataBytes;

  uint8_t h[kWavHeaderSize];
  auto put32 = [&h](size_t off, uint32_t v) {
    h[off] = v & 0xFF; h[off + 1] = (v >> 8) & 0xFF;
    h[off + 2] = (v >> 16) & 0xFF; h[off + 3] = (v >> 24) & 0xFF;
  };
  auto put16 = [&h](size_t off, uint16_t v) {
    h[off] = v & 0xFF; h[off + 1] = (v >> 8) & 0xFF;
  };

  memcpy(h, "RIFF", 4);        put32(4, riffSize);
  memcpy(h + 8, "WAVEfmt ", 8); put32(16, 16);       // fmt chunk size
  put16(20, 1);                                       // PCM
  put16(22, 1);                                       // mono
  put32(24, cfg::kSampleRate);
  put32(28, byteRate);
  put16(32, blockAlign);
  put16(34, cfg::kBitsPerSample);
  memcpy(h + 36, "data", 4);   put32(40, dataBytes);

  file_.write(h, kWavHeaderSize);
}
