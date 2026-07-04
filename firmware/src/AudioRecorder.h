// AudioRecorder.h — INMP441 (I2S) to 16-bit mono WAV on an open file.
#pragma once

#include <Arduino.h>
#include <FS.h>

class AudioRecorder {
 public:
  // Install the I2S driver. Call once at boot.
  bool begin();

  // Start writing a WAV to an already-open file (placeholder header first).
  bool start(fs::File file);

  // Pump audio from I2S to the file. Call in a tight loop while recording.
  // Returns false on write error (recording is aborted).
  bool process();

  // Finalize the WAV header and close the file. Returns duration in ms.
  uint32_t stop();

  bool isRecording() const { return recording_; }
  uint32_t elapsedMs() const;
  // Peak level of the last chunk, 0..100 (for the VU meter).
  uint8_t peakLevel() const { return peakLevel_; }

 private:
  void writeWavHeader(uint32_t dataBytes);

  fs::File file_;
  bool recording_ = false;
  uint32_t startMs_ = 0;
  uint32_t dataBytes_ = 0;
  uint8_t peakLevel_ = 0;
};
