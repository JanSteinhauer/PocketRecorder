// Pocket Voice Recorder — main state machine.
//
// Controls:
//   REC button   short press : start / stop a voice note
//   CMD button   hold        : record a command clip (push-to-talk)
//   MENU button  short press : sync queue to PC now
//   MENU button  long press  : deep sleep immediately
//
// Device sleeps after 60 s idle; the REC button wakes it.

#include <Arduino.h>

#include "AudioRecorder.h"
#include "Button.h"
#include "Config.h"
#include "Storage.h"
#include "Ui.h"
#include "Uploader.h"

namespace {

AudioRecorder recorder;
Storage storage;
Ui ui;
Uploader uploader;

Button btnRecord(cfg::kPinBtnRecord, cfg::kLongPressMs);
Button btnCommand(cfg::kPinBtnCommand, cfg::kLongPressMs);
Button btnMenu(cfg::kPinBtnMenu, cfg::kLongPressMs);

uint32_t lastActivityMs = 0;
bool commandClip = false;  // is the active recording a command clip?

void markActivity() { lastActivityMs = millis(); }

int batteryPercent() {
  // 100k/100k divider: ADC sees half the cell voltage.
  const uint32_t mv = analogReadMilliVolts(cfg::kPinBatteryAdc) * 2;
  if (mv < 1000) return -1;  // nothing connected
  const int pct = map(static_cast<long>(mv), 3300, 4200, 0, 100);
  return constrain(pct, 0, 100);
}

void refreshIdleScreen() {
  ui.showIdle(storage.queueCount(), batteryPercent());
}

void goToSleep() {
  ui.showMessage("Sleeping", "REC button wakes me");
  delay(800);
  ui.off();
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(cfg::kPinBtnRecord), 0);
  esp_deep_sleep_start();
}

void startRecording(bool isCommand) {
  fs::File file = storage.createRecording(isCommand);
  if (!file || !recorder.start(file)) {
    ui.showMessage("SD error!", "check card");
    delay(1500);
    refreshIdleScreen();
    return;
  }
  commandClip = isCommand;
}

void stopRecordingAndMaybeSync() {
  recorder.stop();
  markActivity();

  if (cfg::kAutoSyncAfterStop) {
    const SyncResult r = uploader.syncAll(storage, ui);
    if (!r.wifiOk) ui.showMessage("Saved", "no WiFi - queued");
    else if (r.failed > 0) ui.showMessage("Saved", "some uploads failed");
    else ui.showMessage("Synced", "note sent to PC");
    delay(1200);
  }
  refreshIdleScreen();
}

void syncNow() {
  const SyncResult r = uploader.syncAll(storage, ui);
  if (!r.wifiOk) ui.showMessage("Sync failed", "WiFi not reachable");
  else ui.showMessage("Sync done", nullptr);
  delay(1200);
  markActivity();
  refreshIdleScreen();
}

}  // namespace

void setup() {
  Serial.begin(115200);

  btnRecord.begin();
  btnCommand.begin();
  btnMenu.begin();

  const bool uiOk = ui.begin();
  const bool sdOk = storage.begin();
  const bool micOk = recorder.begin();

  if (!sdOk) ui.showMessage("SD error!", "insert card, reboot");
  else if (!micOk) ui.showMessage("Mic error!", "check INMP441 wiring");
  else if (uiOk) refreshIdleScreen();

  Serial.printf("boot: ui=%d sd=%d mic=%d\n", uiOk, sdOk, micOk);
  markActivity();
}

void loop() {
  const ButtonEvent evRecord = btnRecord.poll();
  btnCommand.poll();  // used via isDown() for push-to-talk
  const ButtonEvent evMenu = btnMenu.poll();

  // ---- while recording: pump audio, update screen, watch for stop ----
  if (recorder.isRecording()) {
    if (!recorder.process()) {
      ui.showMessage("Write error!", "recording aborted");
      delay(1500);
      refreshIdleScreen();
      return;
    }

    static uint32_t lastDraw = 0;
    if (millis() - lastDraw > 150) {
      lastDraw = millis();
      ui.showRecording(recorder.elapsedMs(), recorder.peakLevel(), commandClip);
    }

    const bool stopNote = !commandClip && evRecord == ButtonEvent::ShortPress;
    const bool stopCmd = commandClip && !btnCommand.isDown();
    const bool tooLong = recorder.elapsedMs() > cfg::kMaxRecordingMs;
    if (stopNote || stopCmd || tooLong) stopRecordingAndMaybeSync();
    return;
  }

  // ---- idle ----
  if (evRecord == ButtonEvent::ShortPress) {
    markActivity();
    startRecording(false);
  } else if (btnCommand.isDown()) {
    markActivity();
    startRecording(true);
  } else if (evMenu == ButtonEvent::ShortPress) {
    syncNow();
  } else if (evMenu == ButtonEvent::LongPress) {
    goToSleep();
  }

  if (millis() - lastActivityMs > cfg::kIdleSleepMs) goToSleep();
  delay(5);
}
