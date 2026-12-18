#pragma once

// Grind-by-Sync with a Mahlkönig E64 WS: Tondo as the grinder's espresso
// machine.
//
// IMPORTANT: stays free of LVGL/Arduino/BLE/SDL like the other core headers.
//
// THE LINK. The E64 WS's GBS Coffee Machines > Enable Xenia takes one
// address, and the grinder then talks to it as if it were a Xenia espresso
// machine, over plain HTTP on port 80:
//   GET  /api/v2/mako            every 2 s: the machine's state (GrinderMako)
//   GET  /api/v2/machine         its identity (rarely)
//   POST /api/v2/brewratio       at a grind: the recipe's drink weight + basket
//                                {"SYNC_BEVERAGE_WEIGHT":36,"SYNC_FILTER":2}
//   POST /api/v2/scripts/execute the knob press after the grind: "brew now"
//                                {"ID":9}
// After each shot the grinder compares REAL_EXTRACTION_TIME_MS with the
// recipe's target time and moves its burrs for the next dose.
//
// What the grinder makes of the replies (measured on the owner's unit,
// 2026-12-17, and matching Skamba/gbs-anywhere's model of its firmware):
//   - It only learns from a shot IT asked for: knob press (scripts/execute),
//     THEN the machine enters ACTIVE SERVING (MA_STATUS 3). A shot the machine
//     starts on its own reads as a flush.
//   - It takes the result on the change to ACTIVE FINISHING (MA_STATUS 4), so
//     that state must be held over a poll or two (>= 3 s; we hold 6 s).
//   - MA_EXTRACTION_STATUS stays 1 through FINISHING for a good shot. 2 means
//     USER ABORT: "brew cancelled", the shot is skipped. (A test emulator that
//     sent 2 for "finishing" was why the first trial was always cancelled.)
//   - Going from SERVING straight back to 1 without FINISHING leaves it on
//     "brewing in progress" forever.
//   - It skips shots of 10 s or less and over 80 s.
//   - It refuses to grind unless MA_STATUS is 1 (or 4), the brew boiler reads
//     within 2 C of its set point, and TANK_LEVEL is 1. So reporting the
//     Micra's real temperatures holds grinding during a warm-up (the owner
//     wants that), and standby / no link (MA_STATUS 0) holds it too.
//
// So Tondo reports its own state and nothing more: it does not need to know
// whether the grinder asked for the shot -- the grinder's own logic sorts a
// shot from a flush. GrinderLink turns BrewController's phases into those
// codes; App feeds it every refresh and publishes the result through
// core::RemoteBridge, which the web task (web_ui.cpp) answers the polls from.
//
// NEVER A SHOT. scripts/execute starts the pump on a real Xenia. Here it only
// opens a notice on the screen ("Grinder ready") whose Start shot button is a
// TOUCH: the network still can't run the group (see core/remote.h).

#include <cstddef>
#include <cstdint>

#include "core/brew.h"

namespace core {

// The /api/v2/mako document. Field names in the comments are the wire keys.
struct GrinderMako {
  int status = 0;        // MA_STATUS: 0 off/standby, 1 on, 3 serving, 4 finishing
  int extraction = 0;    // MA_EXTRACTION_STATUS: 0 idle, 1 brewing/done, 2 abort
  uint32_t time_ms = 0;  // REAL_EXTRACTION_TIME_MS: what Grind-by-Sync adjusts from
  float volume = 0;      // PU_SENS_FLOW_METER_VOLUME: the shot's grams (no flow meter)
  float flow = 0;        // PU_SENS_FLOW_METER_FLOWRATE: g/s over the shot so far
  float brew_c = 0;      // BG_SENS_TEMP
  float brew_set = 0;    // BG_SET_TEMP
  int tank = 1;          // TANK_LEVEL: 1 = full (the Micra reports no level)
  int sync_weight = 0;   // MA_SYNC_BEVERAGE_WEIGHT: the last brewratio, echoed
  int sync_filter = 0;   // MA_SYNC_FILTER
};

// What GrinderLink needs from the machine and the shot machinery.
struct GrinderInput {
  bool machine_on = false;  // link connected and powered on
  float brew_c = 0, brew_set = 0;
  ShotPhase phase = ShotPhase::kIdle;
  uint32_t shot_ms = 0;
  float shot_g = 0;  // the shot's grams, as Home shows them
};

class GrinderLink {
 public:
  // How long a finished (or aborted) shot reads ACTIVE FINISHING. The grinder
  // polls every 2 s and takes the result from a poll that sees it.
  static constexpr uint32_t kFinishHoldMs = 6000;

  // Call often (App::refresh, ~2 Hz). Single-threaded: the UI loop.
  void update(uint32_t now_ms, const GrinderInput& in);
  // The grinder's brewratio, echoed in every later mako reply.
  void set_ratio(int weight_g, int filter);
  const GrinderMako& mako() const { return mako_; }

 private:
  GrinderMako mako_;
  bool brewing_ = false;  // the last update saw kBrewing
  bool holding_ = false;  // reporting FINISHING until hold_until_
  bool aborted_ = false;  // ...as a user abort (the shot never reached review)
  uint32_t hold_until_ = 0;
  uint32_t last_ms_ = 0;  // the last shot's time and grams, kept while idle
  float last_g_ = 0;
};

// The grinder's routes' bodies. Each returns the length written (always
// terminated; 0 when `n` is too small).
size_t grinder_mako_json(const GrinderMako& m, char* out, size_t n);
size_t grinder_machine_json(char* out, size_t n);
size_t grinder_ratio_json(int weight_g, int filter, char* out, size_t n);

// The integer after "key": in a small JSON body (the grinder's two writes).
// False when the key or a number after it isn't there.
bool grinder_json_int(const char* body, const char* key, long* out);

// The grinder's drink weight as Tondo's brew-by-weight target, or 0 when it is
// outside what Tondo accepts (5..120 g, as the target stepper).
float grinder_target_g(int weight_g);

}  // namespace core
