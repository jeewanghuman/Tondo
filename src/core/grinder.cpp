#include "core/grinder.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {

namespace {

bool reached(uint32_t now, uint32_t deadline) {
  return static_cast<int32_t>(now - deadline) >= 0;
}

size_t finish(int written, size_t n) {
  if (written < 0 || static_cast<size_t>(written) >= n) return 0;
  return static_cast<size_t>(written);
}

}  // namespace

void GrinderLink::update(uint32_t now_ms, const GrinderInput& in) {
  const bool shot = in.phase == ShotPhase::kBrewing;
  if (shot) {
    brewing_ = true;
    holding_ = false;
    last_ms_ = in.shot_ms;
    last_g_ = in.shot_g;
    mako_.status = 3;  // ACTIVE SERVING
    mako_.extraction = 1;
    mako_.time_ms = in.shot_ms;
    mako_.volume = in.shot_g > 0 ? in.shot_g : 0;
    mako_.flow = in.shot_ms > 0 && in.shot_g > 0
                     ? in.shot_g * 1000.0f / static_cast<float>(in.shot_ms)
                     : 0;
  } else {
    if (brewing_) {
      // The shot just left kBrewing. Into the drip settle / review: a shot to
      // learn from. Straight back to kIdle: under the shot minimum, cut short,
      // or the scale or mode lost mid-shot -- tell the grinder it was aborted
      // so it doesn't learn from a half shot.
      brewing_ = false;
      holding_ = true;
      hold_until_ = now_ms + kFinishHoldMs;
      aborted_ = in.phase == ShotPhase::kIdle;
      // Settling holds the timer's final value (kIdle has reset it: keep the
      // last running one).
      if (!aborted_ && in.shot_ms > 0) last_ms_ = in.shot_ms;
      if (!aborted_ && in.shot_g > 0) last_g_ = in.shot_g;
    }
    if (holding_ && reached(now_ms, hold_until_)) holding_ = false;
    if (holding_) {
      mako_.status = 4;  // ACTIVE FINISHING
      mako_.extraction = aborted_ ? 2 : 1;
    } else {
      mako_.status = in.machine_on ? 1 : 0;
      mako_.extraction = 0;
    }
    mako_.time_ms = last_ms_;  // the last shot stays readable while idle
    mako_.volume = last_g_ > 0 ? last_g_ : 0;
    mako_.flow = 0;
  }
  mako_.brew_c = in.machine_on ? in.brew_c : 0;
  mako_.brew_set = in.machine_on ? in.brew_set : 0;
  mako_.tank = 1;
}

void GrinderLink::set_ratio(int weight_g, int filter) {
  mako_.sync_weight = weight_g;
  mako_.sync_filter = filter;
}

size_t grinder_mako_json(const GrinderMako& m, char* out, size_t n) {
  return finish(
      std::snprintf(out, n,
                    "{\"MA_STATUS\":%d,\"MA_EXTRACTION_STATUS\":%d,"
                    "\"REAL_EXTRACTION_TIME_MS\":%lu,"
                    "\"PU_SENS_FLOW_METER_VOLUME\":%.1f,"
                    "\"PU_SENS_FLOW_METER_FLOWRATE\":%.2f,"
                    "\"BG_SET_TEMP\":%.1f,\"BG_SENS_TEMP\":%.1f,\"TANK_LEVEL\":%d,"
                    "\"script\":\"\",\"TIMESTAMP\":\"\","
                    "\"MA_SYNC_BEVERAGE_WEIGHT\":%d,\"MA_SYNC_FILTER\":%d}",
                    m.status, m.extraction, static_cast<unsigned long>(m.time_ms),
                    static_cast<double>(m.volume), static_cast<double>(m.flow),
                    static_cast<double>(m.brew_set), static_cast<double>(m.brew_c),
                    m.tank, m.sync_weight, m.sync_filter),
      n);
}

size_t grinder_machine_json(char* out, size_t n) {
  // The identity the owner's E64 WS accepted from the test machine. MA_TYPE
  // must say Xenia; the serial is ours, never a real machine's.
  return finish(std::snprintf(out, n,
                              "{\"MA_TYPE\":\"XENIA\",\"ma_type\":\"xenia\","
                              "\"MA_SN\":\"TONDO\",\"FW_VERSION_MAJOR\":3,"
                              "\"FW_VERSION_MINOR\":87,\"ESP_FW_MAJOR\":3,"
                              "\"ESP_FW_MINOR\":87,\"TIMESTAMP\":\"\"}"),
                n);
}

size_t grinder_ratio_json(int weight_g, int filter, char* out, size_t n) {
  return finish(std::snprintf(out, n,
                              "{\"MA_SYNC_BEVERAGE_WEIGHT\":%d,\"MA_SYNC_FILTER\":%d}",
                              weight_g, filter),
                n);
}

bool grinder_json_int(const char* body, const char* key, long* out) {
  if (body == nullptr || key == nullptr) return false;
  const size_t klen = std::strlen(key);
  for (const char* p = std::strstr(body, key); p != nullptr; p = std::strstr(p + 1, key)) {
    // The key must be a whole quoted name: "KEY" followed by ':'.
    if (p == body || p[-1] != '"' || p[klen] != '"') continue;
    const char* q = p + klen + 1;
    while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n') ++q;
    if (*q != ':') continue;
    ++q;
    while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n') ++q;
    if (*q == '"') ++q;  // a number sent as a string ("9")
    char* end = nullptr;
    const long v = std::strtol(q, &end, 10);
    if (end == q) return false;
    *out = v;
    return true;
  }
  return false;
}

float grinder_target_g(int weight_g) {
  if (weight_g < 5 || weight_g > 120) return 0;
  return static_cast<float>(weight_g);
}

}  // namespace core
