#include "platform_esp32/nimble_central.h"

#include <NimBLEDevice.h>

#include <cstring>
#include <mutex>

#include "core/system.h"

namespace {

// The NimBLE host is shared by every central instance. Device main inits it
// up-front (single-threaded); this guard covers any other entry order.
void ensure_host() {
  if (!NimBLEDevice::isInitialized()) NimBLEDevice::init("micra-remote");
  NimBLEDevice::setMTU(247);  // machineCapabilities (~180B) exceeds default MTU
}

// THE CONNECT SLOT. The NimBLE host runs ONE pending GAP connect at a time:
// ble_gap_connect() from a second client while another is pending fails AT
// ONCE with BLE_HS_EALREADY. With the Micra unreachable (machine switched off,
// still booting) its link sits in 8 s attempts ~85% of the time, so every
// scale attempt bounced off instantly — both address types — and went into
// its 3 s backoff, landing only in the Micra's backoff gaps: a scale switched
// on then waited ~10-25 s for its turn. Now an attempt WAITS for the slot, and
// a central that just had it lets a waiting peer go first, so the two links
// take turns one GAP attempt at a time.
std::mutex g_slot_mu;
const void* g_slot_owner = nullptr;  // central whose GAP connect is pending
const void* g_slot_last = nullptr;   // the previous owner (for the hand-off)
int g_slot_waiters = 0;
// Longer than any one attempt (the Micra's 8 s + NimBLE's own 1 s grace), so a
// waiter normally gets the slot; past it, connect() fails into the link's
// ordinary backoff and the loop gets a look at its flags.
constexpr uint32_t kSlotMaxWaitMs = 12000;
constexpr uint32_t kSlotPollMs = 50;

// Initiator scan timing while connecting, in 0.625 ms units. Normal: NimBLE's
// own default, listening continuously (10 ms window every 10 ms). Low duty
// (ICentral::set_low_duty): a 15 ms window every 60 ms = 25% — still catches
// a ~100 ms advertiser within a second or so, while the C6's coexistence
// scheduler keeps three quarters of the airtime for WiFi.
constexpr uint16_t kScanItvl = 16, kScanWindow = 16;
constexpr uint16_t kLowDutyScanItvl = 96, kLowDutyScanWindow = 24;

}  // namespace

namespace platform {

std::vector<core::ScanResult> NimbleCentral::scan(uint32_t ms) {
  ensure_host();
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);  // also fetch scan-response for the full name
  NimBLEScanResults results = scan->getResults(ms, false);

  std::vector<core::ScanResult> found;
  for (int i = 0; i < results.getCount(); ++i) {
    const NimBLEAdvertisedDevice* d = results.getDevice(i);
    const std::string name = d->getName();
    if (name.empty()) continue;

    core::ScanResult r{};
    std::strncpy(r.name, name.c_str(), sizeof(r.name) - 1);
    std::strncpy(r.mac, d->getAddress().toString().c_str(), sizeof(r.mac) - 1);
    r.rssi = d->getRSSI();
    found.push_back(r);
  }
  scan->clearResults();
  return found;
}

bool NimbleCentral::acquire_slot() {
  const uint32_t start = core::now_ms();
  bool waiting = false;
  for (;;) {
    {
      std::lock_guard<std::mutex> lk(g_slot_mu);
      // Free, and fair: the central that had it last lets a waiter go first.
      const bool others_waiting = g_slot_waiters > (waiting ? 1 : 0);
      if (g_slot_owner == nullptr && !(g_slot_last == this && others_waiting)) {
        if (waiting) --g_slot_waiters;
        g_slot_owner = this;
        g_slot_last = this;
        const uint32_t waited = core::now_ms() - start;
        if (waited >= 1000)  // a real wait for the peer, not a poll's worth
          core::logf("BLE: waited %u ms for the connect slot\n",
                     static_cast<unsigned>(waited));
        return true;
      }
      if (hold_.load() || cancelled_.load() ||
          core::now_ms() - start >= kSlotMaxWaitMs) {
        if (waiting) --g_slot_waiters;
        return false;
      }
      if (!waiting) {
        waiting = true;
        ++g_slot_waiters;
      }
    }
    core::sleep_ms(kSlotPollMs);
  }
}

void NimbleCentral::release_slot() {
  std::lock_guard<std::mutex> lk(g_slot_mu);
  if (g_slot_owner == this) g_slot_owner = nullptr;
}

bool NimbleCentral::attempt(const std::string& mac, uint8_t type) {
  // hold_ is checked before EACH attempt: a peer link about to scan cancels
  // the in-flight try, and without this gate the cancelled first attempt
  // would fall straight through into the second one — camping on the radio
  // for another full timeout and starving the scan it just yielded to.
  if (hold_.load() || cancelled_.load()) return false;
  if (!acquire_slot()) return false;
  // Connection parameters stay NimBLE's defaults; only the listening duty
  // while the attempt is pending changes.
  const bool low = low_duty_.load();
  client_->setConnectionParams(
      BLE_GAP_INITIAL_CONN_ITVL_MIN, BLE_GAP_INITIAL_CONN_ITVL_MAX,
      BLE_GAP_INITIAL_CONN_LATENCY, BLE_GAP_INITIAL_SUPERVISION_TIMEOUT,
      low ? kLowDutyScanItvl : kScanItvl, low ? kLowDutyScanWindow : kScanWindow);
  const bool ok = client_->connect(NimBLEAddress(mac, type));
  release_slot();
  return ok;
}

bool NimbleCentral::connect(const std::string& mac, bool prefer_random,
                            uint32_t timeout_ms) {
  ensure_host();
  if (client_ == nullptr) client_ = NimBLEDevice::createClient();
  if (timeout_ms > 0) client_->setConnectTimeout(timeout_ms);
  if (hold_.load()) return false;
  cancelled_.store(false);  // a stale one-shot cancel must not kill this attempt

  if (known_type_ >= 0 && known_mac_ == mac) {
    // A MAC's address type never changes, so once one type has connected the
    // other attempt is pure dead air: it used to cost every reconnect cycle a
    // whole wrong-type timeout (scale: 5 of every 13 s; a public-address
    // scale lost the first 5 s of EVERY cycle to the random try).
    if (!attempt(mac, static_cast<uint8_t>(known_type_))) return false;
  } else {
    // Not learned yet (first connect since boot, or a new MAC): try both,
    // the caller's preferred type first.
    const uint8_t first = prefer_random ? BLE_ADDR_RANDOM : BLE_ADDR_PUBLIC;
    const uint8_t second = prefer_random ? BLE_ADDR_PUBLIC : BLE_ADDR_RANDOM;
    uint8_t used = first;
    if (!attempt(mac, first)) {
      if (hold_.load() || cancelled_.load()) return false;
      used = second;
      if (!attempt(mac, second)) return false;
    }
    known_mac_ = mac;
    known_type_ = used;
    core::logf("BLE: %s connects as a %s address\n", mac.c_str(),
               used == BLE_ADDR_RANDOM ? "random" : "public");
  }

  // Discover everything now so the by-UUID lookups below hit the cache.
  for (NimBLERemoteService* svc : client_->getServices(true)) {
    svc->getCharacteristics(true);
  }
  return true;
}

void NimbleCentral::disconnect() {
  if (client_ != nullptr) client_->disconnect();
}

void NimbleCentral::cancel_connect() {
  // Aborts a pending client_->connect(); the blocked call returns false. Safe
  // cross-thread (posts a cancel into the NimBLE host). No-op when idle.
  // The flag makes the cancel cover the WHOLE connect() call — without it the
  // aborted first address-type attempt falls through to the second, and the
  // "cancelled" connect keeps the radio for another full timeout.
  cancelled_.store(true);
  // ble_gap_conn_cancel() is HOST-WIDE: it aborts whichever connect is
  // pending, so only send it while that connect is ours — a central merely
  // waiting for the slot must not kill its peer's attempt.
  std::lock_guard<std::mutex> lk(g_slot_mu);
  if (client_ != nullptr && g_slot_owner == this) client_->cancelConnect();
}

void NimbleCentral::hold_connects(bool on) {
  hold_.store(on);
  if (on) cancel_connect();  // the level gates NEW attempts; this kills the current one
}

bool NimbleCentral::connected() {
  return client_ != nullptr && client_->isConnected();
}

// Find a discovered characteristic by UUID string ("2a29", "ff11", or 128-bit
// form) across all services — the Micra's parent service UUID isn't published,
// so lookups are service-agnostic. Cached discovery: no I/O here.
static NimBLERemoteCharacteristic* find_char(NimBLEClient* client, const char* uuid) {
  if (client == nullptr || !client->isConnected()) return nullptr;
  const NimBLEUUID want(uuid);
  for (NimBLERemoteService* svc : client->getServices(false)) {
    for (NimBLERemoteCharacteristic* c : svc->getCharacteristics(false)) {
      if (c->getUUID() == want) return c;
    }
  }
  return nullptr;
}

bool NimbleCentral::has_characteristic(const char* uuid) {
  return find_char(client_, uuid) != nullptr;
}

bool NimbleCentral::read(const char* uuid, std::string& out) {
  NimBLERemoteCharacteristic* c = find_char(client_, uuid);
  if (c == nullptr) return false;
  NimBLEAttValue v = c->readValue();
  out.assign(reinterpret_cast<const char*>(v.data()), v.length());
  return true;
}

bool NimbleCentral::write(const char* uuid, const void* data, size_t len,
                          bool with_response) {
  NimBLERemoteCharacteristic* c = find_char(client_, uuid);
  if (c == nullptr) return false;
  // Downgrade to write-without-response where the characteristic doesn't
  // support a response (e.g. scale command chars).
  return c->writeValue(static_cast<const uint8_t*>(data), len,
                       with_response && c->canWrite());
}

bool NimbleCentral::subscribe(const char* uuid, core::ble::NotifyCallback cb) {
  NimBLERemoteCharacteristic* c = find_char(client_, uuid);
  if (c == nullptr) return false;
  return c->subscribe(true, [cb = std::move(cb)](NimBLERemoteCharacteristic* /*c*/,
                                                 uint8_t* data, size_t len,
                                                 bool /*is_notify*/) {
    cb(data, len);
  });
}

}  // namespace platform
