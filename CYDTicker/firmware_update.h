#pragma once

#include <ESPmDNS.h>

#if __has_include("ota_secrets.h")
#include "ota_secrets.h"
#endif

#ifdef TRACKER_OTA_PASSWORD
#include <ArduinoOTA.h>
#include <esp_ota_ops.h>
#endif

namespace FirmwareUpdate {

#ifdef TRACKER_OTA_PASSWORD
constexpr char password[] = TRACKER_OTA_PASSWORD;
static_assert(sizeof(password) == 1 || sizeof(password) >= 17,
              "Use an OTA password of at least 16 characters, or leave it empty to disable OTA.");
#endif

inline void begin() {
  constexpr char hostname[] = "portfolio-tracker";
#ifdef TRACKER_OTA_PASSWORD
  if (password[0]) {
    const auto* running = esp_ota_get_running_partition();
    const auto* target = esp_ota_get_next_update_partition(nullptr);
    if (running && target && target->address != running->address && target->size >= 0x1C0000) {
      ArduinoOTA.setHostname(hostname);
      ArduinoOTA.setPassword(password);
      ArduinoOTA.onStart([]() { Serial.println("OTA upload started."); });
      ArduinoOTA.onEnd([]() { Serial.println("OTA upload complete. Restarting."); });
      ArduinoOTA.onError([](ota_error_t error) { Serial.printf("OTA error: %u\n", unsigned(error)); });
      ArduinoOTA.begin();
      return;
    }
    Serial.println("OTA disabled: install the OTA partition table over USB.");
  }
#endif
  MDNS.begin(hostname);
}

inline void poll() {
#ifdef TRACKER_OTA_PASSWORD
  if (password[0]) ArduinoOTA.handle();
#endif
}

} // namespace FirmwareUpdate
