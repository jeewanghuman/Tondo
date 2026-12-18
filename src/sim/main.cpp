// Host simulator entry point. Renders the UI for each screen profile we support
// into a PNG for visual inspection, then exits. Run via tools/sim.sh.
//
// This file is the host counterpart of src/device/main.cpp: both wire a
// concrete platform (here: FakeMachine + PngDisplay) to the portable UI.

#include "core/remote.h"
#include <cstdio>
#include <cstring>
#include "lvgl.h"
#include "src/core/lv_obj_draw_private.h"  // lv_obj_get_ext_draw_size (saver check)
#include <filesystem>

#include "core/log_ring.h"
#include "core/shot_csv.h"
#include "core/system.h"

#include "platform_host/dir_shot_store.h"
#include "platform_host/fake_battery.h"
#include "platform_host/fake_brew_controller.h"
#include "platform_host/fake_clock.h"
#include "platform_host/fake_display_settings.h"
#include "platform_host/fake_history.h"
#include "platform_host/fake_machine.h"
#include "platform_host/fake_network.h"
#include "platform_host/fake_update_source.h"
#include "platform_host/fake_provisioner.h"
#include "platform_host/fake_scale.h"
#include "platform_host/fake_scale_provisioner.h"
#include "platform_host/fake_settings_backup.h"
#include "platform_host/fake_shot_store.h"
#include "platform_host/fake_sound.h"
#include "platform_host/png_display.h"
#include "ui/app.h"
#include "ui/screen.h"
#include "ui/theme.h"

namespace {

// The bouncing lion is the one thing that redraws every frame for hours, so
// what it invalidates IS the saver's frame cost -- and a PNG can't show it.
// Guard the two things that have each regressed it once: the widget's layout
// box must equal the drawn size (a scaled lv_image otherwise keeps its native
// box), and LVGL's ext-draw padding must be zero (it pads a scaled image by
// its box*(scale-1) -- a 6-7x dirty area on the P4 panels that upscale; see
// start_screensaver). Fails the sim run rather than silently rendering.
bool check_saver_dirty_area(const ui::ScreenProfile& screen) {
  // The artwork saver is its own loaded screen holding just the image.
  lv_obj_t* scr = lv_screen_active();
  lv_obj_t* img = lv_obj_get_child_count(scr) == 1 ? lv_obj_get_child(scr, 0) : nullptr;
  if (img == nullptr) {
    std::fprintf(stderr, "error: screensaver image not found on the saver screen\n");
    return false;
  }
  const int w = lv_obj_get_width(img), h = lv_obj_get_height(img);
  const int ext = lv_obj_get_ext_draw_size(img);
  const int drawn_w = static_cast<int>(lv_image_get_src_width(img)) *
                      static_cast<int>(lv_image_get_scale_x(img)) / LV_SCALE_NONE;
  const int drawn_h = static_cast<int>(lv_image_get_src_height(img)) *
                      static_cast<int>(lv_image_get_scale_y(img)) / LV_SCALE_NONE;
  std::printf("saver %dx%d: art box %dx%d drawn %dx%d ext_draw %d -> %d px/frame\n",
              screen.width, screen.height, w, h, drawn_w, drawn_h, ext,
              (w + 2 * ext) * (h + 2 * ext));
  const bool box_ok = drawn_w >= w - 1 && drawn_w <= w && drawn_h >= h - 1 && drawn_h <= h;
  if (!box_ok || ext != 0) {
    std::fprintf(stderr, "error: screensaver art invalidates more than it draws\n");
    return false;
  }
  return true;
}

bool render(core::IMachine& machine, core::IProvisioner& provisioner,
            core::IBattery& battery, core::IDisplaySettings& disp_settings,
            core::IClock& clock, core::IHistory& history, core::IScale& scale,
            core::IScaleProvisioner& scale_provisioner, core::IBrewController& brew,
            core::INetwork& network, core::IShotStore& shots, ui::ScreenProfile screen,
            const char* out_path, int tab = 0, int settings_section = -1,
            bool token_modal = false, int theme = 0, int stats_section = -1,
            bool clean_lock = false, int shot_modal_id = -1, int history_ym = 0,
            bool backflush = false, bool log_modal = false,
            uint32_t unwired_midshot_ms = 0, bool toast = false,
            bool join_modal = false, bool screensaver = false,
            bool update_modal = false, core::IUpdateSource* updates = nullptr,
            core::ISettingsBackup* backup = nullptr, int backup_modal = 0,
            int round_sheet = 0, bool ready_alert = false, bool scale_battery = false,
            int grinder_notice_g = 0, bool settings_scrolled = false) {
  std::filesystem::path p(out_path);
  if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());

  disp_settings.set_theme(theme);  // build() reads this into ui::theme::set_active
  host::PngDisplay display(screen.width, screen.height);
  static host::FakeSound fake_sound;  // stateless; shared across renders
  ui::App app;
  app.build(machine, provisioner, battery, disp_settings, clock, history, scale,
            scale_provisioner, brew, network, fake_sound, shots, screen, updates,
            backup);
  app.show_tab(tab);
  if (settings_section >= 0) app.select_settings_section(settings_section);
  if (stats_section >= 0) app.select_stats_section(stats_section);
  if (history_ym != 0) app.set_history_filter(history_ym);
  if (token_modal) app.open_token_setup();
  if (join_modal) app.start_token_setup();  // the QR + join-instructions modal
  if (clean_lock) app.start_clean_lock();
  if (backflush) app.open_backflush();
  if (shot_modal_id >= 0) app.open_shot_card(static_cast<uint32_t>(shot_modal_id));
  if (log_modal) app.open_log_modal();
  if (unwired_midshot_ms != 0) app.pose_unwired_midshot(unwired_midshot_ms);
  if (toast)
    app.show_toast("Shot not started: Auto shot is enabled. "
                   "Connect the scale or switch to Manual mode.");
  if (screensaver) app.pose_screensaver();  // bouncing-art saver, start pose
  if (update_modal) app.open_update_modal();
  // 1 = back-up confirm, 2 = the same with WiFi opted out, 3 = restore confirm
  // (4 = its "backup is newer than this firmware" refusal, posed by the fake),
  // 5 = backup done, 6 = restore done, 7 = no card in the slot, 8 = the
  // "Backing up" notice itself (it now holds for kWorkingFloorMs).
  if (backup_modal == 1 || backup_modal == 5 || backup_modal == 7 ||
      backup_modal == 8)
    app.open_backup_modal();
  if (backup_modal == 2) {  // both credentials opted out
    app.open_backup_modal();
    app.set_backup_include_wifi(false);
    app.set_backup_include_token(false);
  }
  if (backup_modal == 3 || backup_modal == 4) app.open_restore_modal();
  if (backup_modal == 8) app.confirm_backup();  // stops at the working notice
  if (backup_modal == 5) {
    app.confirm_backup();
    app.pose_backup_result();
  }
  if (backup_modal == 6) {
    app.open_restore_modal();
    app.confirm_restore();
    app.pose_backup_result();  // no reboot handler in the sim: the notice stays
  }
  // Round glass: 1 = the brew temperature dial, 2 = the steam sheet, 3 = the
  // Milk sheet after its Tare (the fake scale keeps the weight it was given),
  // 4 / 5 = that sheet with its drink / milk list open.
  if (round_sheet == 1) app.open_brew_dial();
  if (round_sheet == 2) app.open_steam_sheet();
  if (round_sheet >= 3 && round_sheet <= 5) {
    app.open_milk_sheet();
    app.milk_tare();
    if (round_sheet == 4) app.milk_open_list(true);
    if (round_sheet == 5) app.milk_open_list(false);
  }
  if (ready_alert) app.pose_ready_alert();  // the end-of-warm-up cover
  if (scale_battery) app.scale_battery_poll();  // a low scale battery's toast
  // The grinder's knob press, after a brewratio of that many grams (-1: the
  // notice alone).
  if (grinder_notice_g != 0) app.pose_grinder_notice(grinder_notice_g);
  if (settings_scrolled) app.pose_settings_scroll_end();
  display.render_frame();
  // (The Clock idle screen has no bouncing artwork to check.)
  if (screensaver &&
      disp_settings.screensaver_style() != core::IDisplaySettings::kSaverClock &&
      !check_saver_dirty_area(screen))
    return false;
  if (screen.round) {
    // A clean copy first, for the user manual (tools/annotate_docs.py cuts it
    // to the circle); the render itself is masked to show what the glass hides.
    const std::filesystem::path glass = p.parent_path() / "glass" / p.filename();
    std::filesystem::create_directories(glass.parent_path());
    if (!display.save_png(glass.string().c_str())) {
      std::fprintf(stderr, "error: failed to write %s\n", glass.string().c_str());
      return false;
    }
    display.mask_round();
  }
  if (!display.save_png(out_path)) {
    std::fprintf(stderr, "error: failed to write %s\n", out_path);
    return false;
  }
  std::printf("wrote %s\n", out_path);
  return true;
}

}  // namespace

int main() {
  host::FakeMachine machine;
  host::FakeProvisioner provisioner;
  host::FakeBattery battery;
  host::FakeDisplaySettings disp;
  host::FakeClock clock;
  host::FakeHistory history;
  host::FakeScale scale;
  host::FakeScaleProvisioner scale_provisioner;
  host::FakeBrewController brew;
  host::FakeNetwork network;
  host::FakeUpdateSource updates;
  host::FakeShotStore shots;
  host::FakeSettingsBackup backup;

  // One PNG per supported layout. Add a line here when a new form factor lands.
  auto r = [&](ui::ScreenProfile s, const char* path, int tab = 0, int sec = -1,
               bool modal = false, int theme = 0, int stats = -1, bool clean_lock = false,
               int shot_id = -1, int history_ym = 0, bool backflush = false,
               bool log_modal = false, uint32_t unwired_midshot_ms = 0,
               bool toast = false, bool join_modal = false, bool screensaver = false,
               bool update_modal = false, int backup_modal = 0, int round_sheet = 0,
               bool ready_alert = false, bool scale_battery = false,
               int grinder_notice_g = 0, bool settings_scrolled = false) {
    return render(machine, provisioner, battery, disp, clock, history, scale,
                  scale_provisioner, brew, network, shots, s, path, tab, sec, modal, theme,
                  stats, clean_lock, shot_id, history_ym, backflush, log_modal,
                  unwired_midshot_ms, toast, join_modal, screensaver, update_modal,
                  &updates, &backup, backup_modal, round_sheet, ready_alert,
                  scale_battery, grinder_notice_g, settings_scrolled);
  };
  // A round (3.4C) render posed outside the round block below, for the manual:
  // same fake state as the rectangular twin beside it, without a battery.
  const ui::ScreenProfile rd{800, 800, 1.0f, true};
  auto r_round = [&](const char* path, auto... args) {
    battery.set_hw(false);
    const bool done = r(rd, path, args...);
    battery.set_hw(true);
    return done;
  };
  bool ok = true;
  // Phone page mailbox (core::RemoteBridge): a refresh applies what the web
  // side posted, through the touch paths, and publishes the live snapshot.
  // No render -- just the round trip, with the state put back afterwards.
  {
    battery.set_hw(false);
    host::PngDisplay display(rd.width, rd.height);
    static host::FakeSound snd;
    static core::RemoteBridge bridge;
    ui::App app;
    app.build(machine, provisioner, battery, disp, clock, history, scale,
              scale_provisioner, brew, network, snd, shots, rd, &updates, &backup);
    app.set_remote(&bridge);
    const int vol0 = disp.ready_chime_volume();
    core::RemoteCmd c;
    c.kind = core::RemoteCmdKind::kSetting;
    c.setting = core::RemoteSetting::kChimeVolume;
    c.value = 40;
    bridge.post(c);
    app.refresh();
    const core::RemoteLive l = bridge.live();
    const int vi = static_cast<int>(core::RemoteSetting::kChimeVolume);
    const bool good = l.seq > 0 && disp.ready_chime_volume() == 40 &&
                      l.settings[vi] == 40.0f &&
                      l.brew_c == machine.snapshot().brew_temp_c;
    disp.set_ready_chime_volume(vol0);
    battery.set_hw(true);
    if (good) {
      std::printf("remote bridge round trip ok\n");
    } else {
      std::fprintf(stderr, "error: remote bridge round trip failed\n");
      ok = false;
    }
  }
  // Grinder link (core::GrinderLink): what the E64 WS reads through a shot.
  // Measured on the owner's grinder: FINISHING with extraction 1 = a shot it
  // learns from, extraction 2 = "brew cancelled"; FINISHING must outlast a
  // 2 s poll.
  {
    core::GrinderLink g;
    core::GrinderInput in;
    in.machine_on = true;
    in.brew_c = 92.5f;
    in.brew_set = 93.0f;
    bool good = true;
    g.update(0, in);
    good &= g.mako().status == 1 && g.mako().extraction == 0;
    in.phase = core::ShotPhase::kBrewing;
    in.shot_ms = 25000;
    in.shot_g = 30.0f;
    g.update(25000, in);
    good &= g.mako().status == 3 && g.mako().extraction == 1 &&
            g.mako().time_ms == 25000 && g.mako().flow > 1.19f && g.mako().flow < 1.21f;
    in.phase = core::ShotPhase::kSettling;
    in.shot_ms = 27500;
    in.shot_g = 36.0f;
    g.update(27500, in);  // a finished shot: FINISHING, extraction 1, the final time
    good &= g.mako().status == 4 && g.mako().extraction == 1 && g.mako().time_ms == 27500;
    in.phase = core::ShotPhase::kReview;
    g.update(27500 + core::GrinderLink::kFinishHoldMs - 1, in);
    good &= g.mako().status == 4;
    g.update(27500 + core::GrinderLink::kFinishHoldMs, in);
    good &= g.mako().status == 1 && g.mako().extraction == 0 && g.mako().time_ms == 27500;
    // Cut short: straight back to kIdle reads as an abort.
    in.phase = core::ShotPhase::kBrewing;
    in.shot_ms = 4000;
    g.update(40000, in);
    in.phase = core::ShotPhase::kIdle;
    in.shot_ms = 0;
    g.update(40500, in);
    good &= g.mako().status == 4 && g.mako().extraction == 2;
    // Standby: 0, and no temperatures to grind on.
    in.machine_on = false;
    g.update(60000, in);
    good &= g.mako().status == 0 && g.mako().brew_c == 0;
    g.set_ratio(36, 2);
    char buf[512];
    good &= core::grinder_mako_json(g.mako(), buf, sizeof(buf)) > 0 &&
            std::strstr(buf, "\"MA_SYNC_BEVERAGE_WEIGHT\":36") != nullptr &&
            std::strstr(buf, "\"MA_STATUS\":0") != nullptr;
    long w = 0, f = 0, id = 0;
    good &= core::grinder_json_int("{\"SYNC_BEVERAGE_WEIGHT\":36,\"SYNC_FILTER\":2}",
                                   "SYNC_BEVERAGE_WEIGHT", &w) && w == 36;
    good &= core::grinder_json_int("{ \"SYNC_BEVERAGE_WEIGHT\" : 36, \"SYNC_FILTER\": 2 }",
                                   "SYNC_FILTER", &f) && f == 2;
    good &= core::grinder_json_int("{\"ID\":\"9\"}", "ID", &id) && id == 9;
    good &= !core::grinder_json_int("{\"XID\":9}", "ID", &id);
    good &= core::grinder_target_g(36) == 36.0f && core::grinder_target_g(300) == 0.0f;
    if (good) {
      std::printf("grinder link ok\n");
    } else {
      std::fprintf(stderr, "error: grinder link check failed\n");
      ok = false;
    }
  }
  // ...and through the mailbox: the grinder's weight becomes the target, the
  // knob press opens the notice, and the live snapshot carries its state.
  {
    battery.set_hw(false);
    host::PngDisplay display(rd.width, rd.height);
    static host::FakeSound snd;
    static core::RemoteBridge bridge;
    const float target0 = brew.snapshot().target_weight_g;
    disp.set_grinder_link(true);
    ui::App app;
    app.build(machine, provisioner, battery, disp, clock, history, scale,
              scale_provisioner, brew, network, snd, shots, rd, &updates, &backup);
    app.set_remote(&bridge);
    core::RemoteCmd c;
    c.kind = core::RemoteCmdKind::kGrinderRatio;
    c.value = 41;
    c.aux = 2;
    bridge.post(c);
    app.refresh();
    const core::RemoteLive l = bridge.live();
    const bool good = l.grinder_enabled && l.grinder.sync_weight == 41 &&
                      l.grinder.sync_filter == 2 && brew.snapshot().target_weight_g == 41.0f &&
                      l.grinder.status == 1 && l.grinder.brew_set > 0;
    brew.set_target_weight_g(target0);
    disp.set_grinder_link(false);
    battery.set_hw(true);
    if (good) {
      std::printf("grinder bridge round trip ok\n");
    } else {
      std::fprintf(stderr, "error: grinder bridge round trip failed\n");
      ok = false;
    }
  }
  ok &= r({800, 480}, "renders/home_800x480.png");
  ok &= r({320, 240}, "renders/home_320x240.png");
  // Round glass (the 3.4C, 800x800): every tab in the content band, tabs in a
  // pill below it, the tray above. The PNGs are masked to the circle (edge in
  // red, off-glass dimmed) so anything the panel would hide is obvious.
  {
    battery.set_hw(false);  // the 3.4C has no battery circuit
    ok &= r(rd, "renders/round_home_800x800.png");
    machine.set_temps(78.0f, 96.0f);
    ok &= r(rd, "renders/round_home_heating_800x800.png");
    machine.set_temps(93.0f, 123.0f);
    ok &= r(rd, "renders/round_toast_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
            false, false, false, true);
    ok &= r(rd, "renders/round_settings_800x800.png", 1);
    ok &= r(rd, "renders/round_micra_controls_800x800.png", 1, ui::kSectionMicraControls);
    ok &= r(rd, "renders/round_device_display_800x800.png", 1, ui::kSectionDeviceDisplay);
    ok &= r(rd, "renders/round_micra_bt_800x800.png", 1, ui::kSectionMicraBt);
    ok &= r(rd, "renders/round_device_wifi_800x800.png", 1, ui::kSectionDeviceWifi);
    ok &= r(rd, "renders/round_device_sound_800x800.png", 1, ui::kSectionDeviceSound);
    disp.set_grinder_link(true);
    ok &= r(rd, "renders/round_device_grinder_800x800.png", 1, ui::kSectionDeviceGrinder);
    // The grinder's knob press: ready (Auto shot, scale connected), and
    // refused (Manual) -- the reason and a disabled Start shot. The pose's
    // brewratio sets the fake's target: put it back for the renders after.
    {
      const float target0 = brew.snapshot().target_weight_g;
      ok &= r(rd, "renders/round_grinder_notice_800x800.png", 0, -1, false, 0, -1, false, -1,
              0, false, false, 0, false, false, false, false, 0, 0, false, false, 36);
      brew.set_shot_mode(core::ShotMode::kManual);
      ok &= r(rd, "renders/round_grinder_notice_manual_800x800.png", 0, -1, false, 0, -1,
              false, -1, 0, false, false, 0, false, false, false, false, 0, 0, false, false,
              36);
      brew.set_shot_mode(core::ShotMode::kAuto);
      brew.set_target_weight_g(target0);
    }
    disp.set_grinder_link(false);
    ok &= r(rd, "renders/round_device_800x800.png", 1, ui::kSectionDevice);
    ok &= r(rd, "renders/round_scale_settings_800x800.png", 1, ui::kSectionScaleSettings);
    ok &= r(rd, "renders/round_scale_graph_800x800.png", 1, ui::kSectionScaleGraph);
    ok &= r(rd, "renders/round_device_time_800x800.png", 1, ui::kSectionDeviceTime);
    network.set_ntp_seconds_since_sync(42);  // Auto time has set the clock
    ok &= r(rd, "renders/round_device_time_auto_800x800.png", 1, ui::kSectionDeviceTime);
    network.set_ntp_seconds_since_sync(-1);
    ok &= r(rd, "renders/round_stats_800x800.png", 2, -1, false, 0, ui::kStatsBrew);
    ok &= r(rd, "renders/round_stats_steam_800x800.png", 2, -1, false, 0, ui::kStatsBoiler);
    disp.set_use_fahrenheit(true);  // the axis picks round numbers in the user's unit
    ok &= r(rd, "renders/round_stats_f_800x800.png", 2, -1, false, 0, ui::kStatsBrew);
    disp.set_use_fahrenheit(false);
    ok &= r(rd, "renders/round_device_about_800x800.png", 1, ui::kSectionDeviceAbout);
    ok &= r(rd, "renders/round_device_about_micra_800x800.png", 1, ui::kSectionDeviceAbout,
            false, 0, -1, false, -1, 0, false, false, 0, false, false, false, false, 0,
            0, false, false, 0, true);
    ok &= r(rd, "renders/round_token_modal_800x800.png", 0, -1, true);
    ok &= r(rd, "renders/round_clean_lock_800x800.png", 0, -1, false, 0, -1, true);
    ok &= r(rd, "renders/round_screensaver_800x800.png", 0, -1, false, 0, -1, false, -1,
            0, false, false, false, false, false, true);
    // The end of a warm-up, with the steam boiler on (both temperatures). The
    // alert clears itself unless the machine is Ready, so both boilers sit
    // at their set points for this one.
    machine.set_temps(93.0f, 131.0f);
    ok &= r(rd, "renders/round_ready_alert_800x800.png", 0, -1, false, 0, -1, false, -1,
            0, false, false, 0, false, false, false, false, 0, 0, true);
    machine.set_temps(93.0f, 123.0f);
    disp.set_screensaver_style(core::IDisplaySettings::kSaverClock);
    ok &= r(rd, "renders/round_screensaver_clock_800x800.png", 0, -1, false, 0, -1, false,
            -1, 0, false, false, false, false, false, true);
    disp.set_screensaver_style(core::IDisplaySettings::kSaverLion);
    updates.set_available(true);
    ok &= r(rd, "renders/round_update_modal_800x800.png", 0, -1, false, 0, -1, false, -1,
            0, false, false, false, false, false, false, true);
    updates.set_available(false);
    ok &= r(rd, "renders/round_backflush_800x800.png", 1, -1, false, 0, -1, false, -1, 0,
            true);
    ok &= r(rd, "renders/round_shot_card_800x800.png", 2, -1, false, 0, ui::kStatsHistory,
            false, 14);
    // The liquid-glass Home (round + no scale): ready, heating, standby, and
    // the Settings tab with the glass dock but no backdrop.
    scale_provisioner.set_saved(false);
    ok &= r(rd, "renders/round_home_noscale_800x800.png");
    machine.set_temps(78.0f, 96.0f);
    ok &= r(rd, "renders/round_home_glass_heating_800x800.png");
    machine.set_temps(93.0f, 123.0f);
    machine.set_power(false);
    ok &= r(rd, "renders/round_home_glass_standby_800x800.png");
    machine.set_power(true);
    ok &= r(rd, "renders/round_settings_glass_800x800.png", 1);
    ok &= r(rd, "renders/round_dial_800x800.png", 0, -1, false, 0, -1, false, -1, 0, false,
            false, 0, false, false, false, false, 0, 1);
    ok &= r(rd, "renders/round_steam_sheet_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
            false, false, 0, false, false, false, false, 0, 2);
    scale_provisioner.set_saved(true);
    // With a scale: idle (weight / Tare / shot pill), a shot running (ring =
    // progress, weight as the numerals, flow graph), and the review.
    ok &= r(rd, "renders/round_home_scale_800x800.png");
    // The scale battery at its low mark: red in the weight capsule, and the
    // one-time toast (App::scale_battery_poll) over the bottom of the band.
    scale.set_battery(12);
    ok &= r(rd, "renders/round_home_scale_lowbatt_800x800.png", 0, -1, false, 0, -1,
            false, -1, 0, false, false, 0, false, false, false, false, 0, 0, false, true);
    scale.set_battery(78);
    // The Milk sheet: a latte's whole milk (170 ml = 175 g), part poured,
    // and on target.
    scale.set_weight(133.0f);
    ok &= r(rd, "renders/round_milk_800x800.png", 0, -1, false, 0, -1, false, -1, 0, false,
            false, 0, false, false, false, false, 0, 3);
    scale.set_weight(176.0f);
    ok &= r(rd, "renders/round_milk_done_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
            false, false, 0, false, false, false, false, 0, 3);
    ok &= r(rd, "renders/round_milk_drinks_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
            false, false, 0, false, false, false, false, 0, 4);
    ok &= r(rd, "renders/round_milk_types_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
            false, false, 0, false, false, false, false, 0, 5);
    scale.set_weight(36.4f);
    brew.set_wired_paddle(false);  // the mid-shot pose back-fills an unwired shot
    brew.set_phase(core::ShotPhase::kBrewing);
    brew.set_shot_ms(24000);
    ok &= r(rd, "renders/round_shot_800x800.png", 0, -1, false, 0, -1, false, -1, 0, false,
            false, 24000);
    brew.set_wired_paddle(true);
    // A shot started from the grinder notice: the pill is its Stop.
    brew.set_soft_shot(true);
    ok &= r(rd, "renders/round_shot_stop_800x800.png");
    brew.set_soft_shot(false);
    brew.set_phase(core::ShotPhase::kReview);
    ok &= r(rd, "renders/round_review_800x800.png");
    brew.set_phase(core::ShotPhase::kIdle);
    brew.set_shot_ms(27000);
    ok &= r(rd, "renders/round_micra_controls_glass_800x800.png", 1, ui::kSectionMicraControls);
    ok &= r(rd, "renders/round_history_800x800.png", 2, -1, false, 0, ui::kStatsHistory);
    battery.set_hw(true);
  }
  // Scrolling strip-chart graph (the non-default style; scope is the default).
  disp.set_scope_graph(false);
  ok &= r({800, 480}, "renders/home_scroll_800x480.png");
  disp.set_scope_graph(true);
  // Sleeping Umbra: a sleep-capable scale with its link switched off shows the
  // SCALE card as "Sleeping" (muted dot) with Connect armed to wake it.
  scale.set_umbra(true);
  scale.set_connected(false);
  scale_provisioner.set_connect_enabled(false);
  ok &= r({800, 480}, "renders/home_sleeping_800x480.png");
  scale_provisioner.set_connect_enabled(true);
  scale.set_connected(true);
  scale.set_umbra(false);
  // Heating: machine on but boilers still below target — the inferred state
  // shows an amber (pulsing on-device) dot + "Heating" instead of "Ready".
  machine.set_temps(78.0f, 96.0f);
  ok &= r({800, 480}, "renders/home_heating_800x480.png");
  ok &= r({320, 240}, "renders/home_heating_320x240.png");
  machine.set_temps(93.0f, 123.0f);
  // Unwired mode (paddle harness not in use): the shot button arms the weight-
  // stream detector ("Detect") instead of the auto-stop, pill shows Ready.
  brew.set_wired_paddle(false);
  ok &= r({800, 480}, "renders/home_unwired_800x480.png");
  // Mid-shot handoff: the detector just confirmed — the graph back-fills the
  // shot (3 s lead-in + ramp) from the capture ring (see pose_unwired_midshot).
  brew.set_phase(core::ShotPhase::kBrewing);
  brew.set_shot_ms(9000);
  ok &= r({800, 480}, "renders/home_unwired_midshot_800x480.png", 0, -1, false, 0,
          -1, false, -1, 0, false, false, 9000);
  // The same shot at 24 s: under the default Continuous window growth the
  // trace fills the width and the caption reads the elapsed seconds (Snap
  // would show it at the 30 s step). Smooth's ease can't be caught in a still.
  brew.set_shot_ms(24000);
  ok &= r({800, 480}, "renders/home_shot_continuous_800x480.png", 0, -1, false, 0,
          -1, false, -1, 0, false, false, 24000);
  brew.set_phase(core::ShotPhase::kIdle);
  brew.set_shot_ms(27000);
  brew.set_wired_paddle(true);
  // Shot-refused toast (paddle flipped, Auto/Detect armed, no scale): the
  // transient message card over the live Home.
  ok &= r({800, 480}, "renders/toast_refuse_800x480.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, true);
  ok &= r({320, 240}, "renders/toast_refuse_320x240.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, true);
  // No-scale Home (classic layout) — toggle the fake to "no scale saved".
  scale_provisioner.set_saved(false);
  ok &= r({320, 240}, "renders/home_noscale_320x240.png");
  ok &= r({800, 480}, "renders/home_noscale_800x480.png");
  ok &= r({1024, 600}, "renders/home_noscale_1024x600.png");
  scale_provisioner.set_saved(true);
  ok &= r({800, 480}, "renders/settings_800x480.png", 1);
  // Cleaning lock: full-screen touch-lockout countdown (over Home, like the
  // token modal — the overlay hides the tabview either way).
  ok &= r({800, 480}, "renders/clean_lock_800x480.png", 0, -1, false, 0, -1, true);
  ok &= r({320, 240}, "renders/clean_lock_320x240.png", 0, -1, false, 0, -1, true);
  // Bouncing-logo screensaver (start pose; on-device it drifts + recolors).
  // Also at the P4 sizes that scale the lion (its check above is what
  // caught the v0.12.0 saver regression there).
  ok &= r({1280, 720, 1.5f}, "renders/screensaver_1280x720.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, true);
  ok &= r({1280, 800, 1.6f}, "renders/screensaver_1280x800.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, true);
  ok &= r({320, 240}, "renders/screensaver_320x240.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, true);
  // No such board: a height between tiers that has to UPSCALE the nearest
  // lion, so the stretch fallback (and its ext-draw clamp) stays exercised.
  ok &= r({1280, 960}, "renders/screensaver_fallback_1280x960.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, true);
  ok &= r({800, 480}, "renders/screensaver_800x480.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, true);
  // Update-available modal (canned notes from FakeUpdateSource).
  updates.set_available(true);
  ok &= r({800, 480}, "renders/update_modal_800x480.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, false, false, true);
  updates.set_available(false);
  // Backflush cleaning (Settings > Micra): the prompt screen, and mid-sequence
  // with the cycle readout (the fake poses a running sequence the real
  // controller would advance from its poll).
  ok &= r({800, 480}, "renders/backflush_prompt_800x480.png", 1, -1, false, 0, -1,
          false, -1, 0, true);
  ok &= r({320, 240}, "renders/backflush_prompt_320x240.png", 1, -1, false, 0, -1,
          false, -1, 0, true);
  brew.set_backflush(true, 3, true, 2400);
  ok &= r({800, 480}, "renders/backflush_running_800x480.png", 1, -1, false, 0, -1,
          false, -1, 0, true);
  ok &= r({320, 240}, "renders/backflush_running_320x240.png", 1, -1, false, 0, -1,
          false, -1, 0, true);
  brew.set_backflush(false, 0, false, 0);
  ok &= r({320, 240}, "renders/settings_320x240.png", 1);
  ok &= r({320, 240}, "renders/micra_320x240.png", 1, ui::kSectionMicra);  // chooser
  ok &= r({320, 240}, "renders/micra_bt_320x240.png", 1, ui::kSectionMicraBt);
  ok &= r({320, 240}, "renders/micra_controls_320x240.png", 1, ui::kSectionMicraControls);
  ok &= r({800, 480}, "renders/micra_controls_800x480.png", 1, ui::kSectionMicraControls);
  ok &= r({320, 240}, "renders/micra_cleaning_320x240.png", 1, ui::kSectionMicraCleaning);
  ok &= r({800, 480}, "renders/micra_cleaning_800x480.png", 1, ui::kSectionMicraCleaning);
  ok &= r({320, 240}, "renders/scale_bt_320x240.png", 1, ui::kSectionScaleBt);
  ok &= r({800, 480}, "renders/scale_bt_800x480.png", 1, ui::kSectionScaleBt);
  ok &= r_round("renders/round_scale_bt_800x800.png", 1, ui::kSectionScaleBt);
  // Cleaning page with Auto flush on, so the Flush delay row is visible (the
  // user manual's screenshot needs all three rows).
  brew.set_flush_s(3);
  ok &= r({800, 480}, "renders/micra_cleaning_on_800x480.png", 1, ui::kSectionMicraCleaning);
  ok &= r_round("renders/round_micra_cleaning_on_800x800.png", 1, ui::kSectionMicraCleaning);
  brew.set_flush_s(0);
  ok &= r({320, 240}, "renders/scale_settings_320x240.png", 1, ui::kSectionScaleSettings);
  ok &= r({800, 480}, "renders/scale_settings_800x480.png", 1, ui::kSectionScaleSettings);
  ok &= r({320, 240}, "renders/scale_graph_320x240.png", 1, ui::kSectionScaleGraph);
  ok &= r({800, 480}, "renders/scale_graph_800x480.png", 1, ui::kSectionScaleGraph);
  // Scale > Device settings (stored on the scale): live values, and the
  // link-down state where the rows disable ("--") behind a Connect prompt.
  ok &= r({800, 480}, "renders/scale_device_800x480.png", 1, ui::kSectionScaleDevice);
  ok &= r_round("renders/round_scale_device_800x800.png", 1, ui::kSectionScaleDevice);
  scale.set_connected(false);
  scale_provisioner.set_connect_enabled(false);
  ok &= r({800, 480}, "renders/scale_device_disc_800x480.png", 1,
          ui::kSectionScaleDevice);
  scale_provisioner.set_connect_enabled(true);
  scale.set_connected(true);
  // Lunar persona: Unit row + the read-only Mode row (bare text, no chip).
  scale.set_lunar(true);
  ok &= r({800, 480}, "renders/scale_device_lunar_800x480.png", 1,
          ui::kSectionScaleDevice);
  scale.set_lunar(false);
  ok &= r({800, 480}, "renders/micra_bt_800x480.png", 1, ui::kSectionMicraBt);
  ok &= r({320, 240}, "renders/device_320x240.png", 1, ui::kSectionDevice);  // chooser
  ok &= r({800, 480}, "renders/device_800x480.png", 1, ui::kSectionDevice);
  ok &= r({320, 240}, "renders/device_display_320x240.png", 1, ui::kSectionDeviceDisplay);
  ok &= r({320, 240}, "renders/device_time_320x240.png", 1, ui::kSectionDeviceTime);
  ok &= r({320, 240}, "renders/device_wifi_320x240.png", 1, ui::kSectionDeviceWifi);
  ok &= r({800, 480}, "renders/device_display_800x480.png", 1, ui::kSectionDeviceDisplay);
  ok &= r({800, 480}, "renders/device_time_800x480.png", 1, ui::kSectionDeviceTime);
  ok &= r({800, 480}, "renders/device_wifi_800x480.png", 1, ui::kSectionDeviceWifi);
  ok &= r({320, 240}, "renders/device_sound_320x240.png", 1, ui::kSectionDeviceSound);
  ok &= r({800, 480}, "renders/device_sound_800x480.png", 1, ui::kSectionDeviceSound);
  // Time & date once Auto time has set the clock: the pickers give way to a note.
  network.set_ntp_seconds_since_sync(42);
  ok &= r({800, 480}, "renders/device_time_auto_800x480.png", 1, ui::kSectionDeviceTime);
  network.set_ntp_seconds_since_sync(-1);

  // Settings > Tondo > Backup: the page in its three card states, then the two
  // confirmations (the whole point of the flow is what those two say).
  backup.pose_empty_card();
  ok &= r({800, 480}, "renders/device_backup_empty_800x480.png", 1, ui::kSectionDeviceBackup);
  backup.pose_backup_present();
  ok &= r({800, 480}, "renders/device_backup_800x480.png", 1, ui::kSectionDeviceBackup);
  ok &= r_round("renders/round_device_backup_800x800.png", 1, ui::kSectionDeviceBackup);
  ok &= r_round("renders/round_backup_modal_800x800.png", 1, ui::kSectionDeviceBackup,
                false, 0, -1, false, -1, 0, false, false, false, false, false, false,
                false, 1);
  ok &= r({1280, 720, 1.5f}, "renders/device_backup_1280x720.png", 1, ui::kSectionDeviceBackup);
  ok &= r({1280, 720, 1.5f}, "renders/backup_modal_1280x720.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 1);
  ok &= r({800, 480}, "renders/backup_modal_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 1);
  ok &= r({800, 480}, "renders/backup_modal_optout_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 2);
  ok &= r({800, 480}, "renders/restore_modal_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 3);
  ok &= r({1280, 720, 1.5f}, "renders/restore_modal_1280x720.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 3);
  backup.pose_backup_present(/*with_wifi=*/false, /*newer=*/false, /*with_token=*/false);
  ok &= r({800, 480}, "renders/restore_modal_optout_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 3);
  backup.pose_backup_present();
  ok &= r({800, 480}, "renders/backup_working_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 8);
  ok &= r({800, 480}, "renders/backup_done_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 5);
  ok &= r({800, 480}, "renders/restore_done_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 6);
  backup.pose_no_card();
  ok &= r({800, 480}, "renders/backup_no_card_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 7);
  backup.pose_backup_present(/*with_wifi=*/false, /*newer=*/true);
  ok &= r({800, 480}, "renders/restore_too_new_800x480.png", 1, ui::kSectionDeviceBackup,
          false, 0, -1, false, -1, 0, false, false, false, false, false, false, false, 4);
  backup.pose_backup_present();

  // 7" 1024x600 (ESP32-S3-Touch-LCD-7B): the XL tier.
  ok &= r({1024, 600}, "renders/home_1024x600.png");
  ok &= r({1024, 600}, "renders/settings_1024x600.png", 1);
  ok &= r({1024, 600}, "renders/micra_bt_1024x600.png", 1, ui::kSectionMicraBt);
  ok &= r({1024, 600}, "renders/scale_settings_1024x600.png", 1, ui::kSectionScaleSettings);
  ok &= r({1024, 600}, "renders/device_1024x600.png", 1, ui::kSectionDevice);
  ok &= r({1024, 600}, "renders/device_display_1024x600.png", 1, ui::kSectionDeviceDisplay);

  // 5" 1280x720 (ESP32-P4-WIFI6-Touch-LCD-5): the wide (800x480) layout at
  // 1.5x — high pixel density, so elements keep (slightly exceed) the 4.3"'s
  // physical size instead of shrinking.
  const ui::ScreenProfile p5{1280, 720, 1.5f};
  ok &= r(p5, "renders/home_1280x720.png");
  ok &= r(p5, "renders/settings_1280x720.png", 1);
  ok &= r(p5, "renders/micra_bt_1280x720.png", 1, ui::kSectionMicraBt);
  ok &= r(p5, "renders/device_1280x720.png", 1, ui::kSectionDevice);
  ok &= r(p5, "renders/device_display_1280x720.png", 1, ui::kSectionDeviceDisplay);
  ok &= r(p5, "renders/stats_brew_1280x720.png", 2, -1, false, 0, ui::kStatsBrew);
  // Token modal over Home (modal over Settings hits a known LVGL draw loop).
  ok &= r(p5, "renders/token_modal_1280x720.png", 0, -1, true);
  ok &= r({800, 480}, "renders/token_modal_800x480.png", 0, -1, true);
  // Portal-join modal: WIFI: QR + manual instructions (token flow; the WiFi
  // flow shows the same layout with different copy).
  ok &= r({800, 480}, "renders/join_modal_800x480.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, true);
  ok &= r_round("renders/round_join_modal_800x800.png", 0, -1, false, 0, -1, false, -1, 0,
                false, false, false, false, true);
  ok &= r({320, 240}, "renders/join_modal_320x240.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, true);
  ok &= r(p5, "renders/join_modal_1280x720.png", 0, -1, false, 0, -1,
          false, -1, 0, false, false, false, false, true);
  scale_provisioner.set_saved(false);
  ok &= r(p5, "renders/home_noscale_1280x720.png");
  scale_provisioner.set_saved(true);

  // 8" 1280x800 (ESP32-P4-WIFI6-Touch-LCD-X 8"): 1.6x for a logical 800x500 —
  // the 4.3-class width exactly; the extra 20dp of height goes to the
  // flex-grow regions (home hero card, graphs, history list). The X 7" is
  // pixel-identical to the p5 profile above (same 1280x720 @ 1.5x).
  const ui::ScreenProfile x8{1280, 800, 1.6f};
  ok &= r(x8, "renders/home_1280x800.png");
  ok &= r(x8, "renders/settings_1280x800.png", 1);
  ok &= r(x8, "renders/stats_brew_1280x800.png", 2, -1, false, 0, ui::kStatsBrew);
  ok &= r(x8, "renders/stats_history_1280x800.png", 2, -1, false, 0, ui::kStatsHistory);

  // Stats tab (tab 2): graph sections + info.
  ok &= r({320, 240}, "renders/stats_brew_320x240.png", 2, -1, false, 0, ui::kStatsBrew);
  ok &= r({800, 480}, "renders/stats_brew_800x480.png", 2, -1, false, 0, ui::kStatsBrew);
  ok &= r({320, 240}, "renders/device_about_320x240.png", 1, ui::kSectionDeviceAbout);
  ok &= r({800, 480}, "renders/device_about_800x480.png", 1, ui::kSectionDeviceAbout);
  // Log-viewer modal (Tondo > About > Diagnostic log): seed the ring with a plausible
  // boot-and-brew trace so the render shows real content with stamps.
  core::log_ring().set_clock(&clock);
  core::logf("log: ring 64 KB (PSRAM)\n");
  core::logf("Micra remote: sim\n");
  core::logf("reset reason: power-on (1)\n");
  core::logf("Display up: 800 x 480\n");
  core::logf("BLE: connecting to saved Micra F0:E1:D2:C3:B4:A5\n");
  core::logf("Micra connected; machine ON\n");
  core::logf("SCALE: Umbra connected, battery 78%%\n");
  core::logf("Brew: paddle ON edge (phase 0)\n");
  core::logf("Brew: target 36.0g reached in 27.4s -> paddle off\n");
  core::logf("Brew: paddle OFF edge (phase 2)\n");
  core::logf("ShotStore: saved shot 15 (548 samples)\n");
  ok &= r({800, 480}, "renders/device_log_800x480.png", 1, ui::kSectionDeviceAbout, false, 0,
          -1, false, -1, 0, false, true);
  ok &= r({1024, 600}, "renders/stats_brew_1024x600.png", 2, -1, false, 0, ui::kStatsBrew);
  ok &= r({1024, 600}, "renders/stats_boiler_1024x600.png", 2, -1, false, 0, ui::kStatsBoiler);
  ok &= r({1024, 600}, "renders/device_about_1024x600.png", 1, ui::kSectionDeviceAbout);

  // Shot history (Stats > History): metrics + filters + list, the guidance
  // card (no SD), and the full-screen shot-card modal.
  ok &= r({800, 480}, "renders/stats_history_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory);
  ok &= r({320, 240}, "renders/stats_history_320x240.png", 2, -1, false, 0,
          ui::kStatsHistory);
  ok &= r({1024, 600}, "renders/stats_history_1024x600.png", 2, -1, false, 0,
          ui::kStatsHistory);
  ok &= r(p5, "renders/stats_history_1280x720.png", 2, -1, false, 0, ui::kStatsHistory);
  shots.set_available(false);
  shots.set_medium(core::MediumState::kNone, "");
  ok &= r({800, 480}, "renders/stats_history_nosd_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory);
  // Unsupported card (e.g. a 64GB+ card still on its factory exFAT).
  shots.set_medium(core::MediumState::kBadFormat, "exFAT");
  ok &= r({800, 480}, "renders/stats_history_exfat_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory);
  shots.set_medium(core::MediumState::kOk, "FAT");
  shots.set_available(true);
  // Month filter engaged (May 2026 from the canned data).
  ok &= r({800, 480}, "renders/stats_history_may_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory, false, -1, 202605);
  // Stats reset 3 days ago: Total card caption flips to "Since ...".
  shots.set_stats_since(1781528100ll - 3 * 86400);
  ok &= r({800, 480}, "renders/stats_history_reset_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory);
  shots.set_stats_since(0);
  // Card full: the capacity footer goes loud (saves are being dropped).
  shots.set_storage(32000000000ull, 1000000ull, true);
  ok &= r({800, 480}, "renders/stats_history_full_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory);
  shots.set_storage(32000000000ull, 12400000000ull, false);
  ok &= r({800, 480}, "renders/shot_card_800x480.png", 2, -1, false, 0,
          ui::kStatsHistory, false, 14);
  ok &= r({320, 240}, "renders/shot_card_320x240.png", 2, -1, false, 0,
          ui::kStatsHistory, false, 14);

  // Theme previews: Home in every color scheme, plus a Device panel in one alt
  // scheme to show themed controls + scrollbar.
  for (int i = 0; i < ui::theme::count(); ++i) {
    char path[64];
    std::snprintf(path, sizeof(path), "renders/theme%d_320x240.png", i);
    ok &= r({320, 240}, path, 0, -1, false, i);
  }
  ok &= r({320, 240}, "renders/device_espresso_320x240.png", 1,
          ui::kSectionDeviceDisplay, false, 2);

  // Exercise the on-disk store format end-to-end: push one canned record
  // through DirShotStore -> sim_sd/Tondo — the exact CSV files the device
  // writes, inspectable on the laptop.
  {
    core::ShotRecord rec;
    if (shots.read(14, rec)) {
      host::DirShotStore dir_store("sim_sd");
      dir_store.save(rec);
      std::printf("wrote sim_sd/%s (index + samples)\n", core::kShotDirName);
      // Exercise remove(): save a second record and delete it again — the
      // samples unlink + index rewrite is the same flow the device store runs.
      const int before = dir_store.count();
      dir_store.save(rec);
      core::ShotSummary newest;
      if (dir_store.list(&newest, 1, 0) != 1 || !dir_store.remove(newest.id) ||
          dir_store.count() != before) {
        std::fprintf(stderr, "error: DirShotStore remove() round-trip failed\n");
        ok = false;
      }
    } else {
      ok = false;
    }
  }
  return ok ? 0 : 1;
}
