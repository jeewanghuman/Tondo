#pragma once

#include <atomic>
#include <string>
#include <vector>

#include "core/ble.h"

// NimBLE implementation of the core::ble::ICentral port — the ESP32's GATT
// transport. One instance per link (each owns one NimBLEClient); the NimBLE
// host itself is a process-wide singleton initialised on first use (or earlier
// by device main), and holds all links' connections concurrently (default
// max-connections = 3).

class NimBLEClient;  // fwd — keep NimBLE headers out of everything upstream

namespace platform {

class NimbleCentral : public core::ble::ICentral {
 public:
  NimbleCentral() = default;

  std::vector<core::ScanResult> scan(uint32_t ms) override;
  bool connect(const std::string& mac, bool prefer_random,
               uint32_t timeout_ms) override;
  void disconnect() override;
  bool connected() override;
  void cancel_connect() override;
  void hold_connects(bool on) override;
  void set_low_duty(bool on) override { low_duty_.store(on); }

  bool has_characteristic(const char* uuid) override;
  bool read(const char* uuid, std::string& out) override;
  bool write(const char* uuid, const void* data, size_t len,
             bool with_response) override;
  bool subscribe(const char* uuid, core::ble::NotifyCallback cb) override;

 private:
  // One GAP attempt at one address type, inside the host-wide connect slot
  // (see the .cpp: the host runs one pending connect at a time).
  bool attempt(const std::string& mac, uint8_t type);
  bool acquire_slot();
  void release_slot();

  NimBLEClient* client_ = nullptr;  // created lazily; reused across connects
  // While set, connect() fails fast (checked before EACH address-type attempt)
  // and the in-flight attempt was cancelled — see ICentral::hold_connects.
  std::atomic<bool> hold_{false};
  // One-shot: cancel_connect() aborts the whole in-flight connect() (both
  // address-type attempts), not just the current GAP attempt. Cleared at the
  // start of each connect() call.
  std::atomic<bool> cancelled_{false};
  std::atomic<bool> low_duty_{false};  // see ICentral::set_low_duty
  // The address type that last connected to known_mac_ (-1 = not learned).
  // RAM only: the first connect after a boot tries both types. Touched only
  // by the owning link's thread, inside connect().
  std::string known_mac_;
  int known_type_ = -1;
};

}  // namespace platform
