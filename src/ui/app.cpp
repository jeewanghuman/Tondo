#include "ui/app.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include <lvgl.h>

#include "core/log_ring.h"
#include "core/milk.h"
#include "core/system.h"
#include "ui/glass.h"
#include "ui/icons.h"
#include "ui/saver_art.h"
#include "ui/shot_card.h"
#include "ui/stats_tab.h"
#include "ui/theme.h"
#include "ui/timezones.h"
#include "ui/units.h"
#include "ui/widgets.h"
#include "version.h"


LV_FONT_DECLARE(font_outfit_hero);
namespace {

void style_tab_button(lv_obj_t* btn, const lv_font_t* font) {
  lv_obj_set_style_text_font(btn, font, 0);
  lv_obj_set_style_text_color(btn, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
  lv_obj_set_style_radius(btn, ui::dp(10), 0);
  lv_obj_set_style_border_width(btn, 0, 0);
  lv_obj_set_style_shadow_width(btn, 0, 0);  // kill LVGL's default (blue, unthemed) shadow

  lv_obj_set_style_text_color(btn, lv_color_hex(ui::theme::text()), LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(btn, lv_color_hex(ui::theme::accent()), LV_STATE_CHECKED);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_STATE_CHECKED);
  lv_obj_set_style_border_width(btn, 0, LV_STATE_CHECKED);  // kill the theme's blue indicator
  lv_obj_set_style_shadow_width(btn, 0, LV_STATE_CHECKED);
}

// Round glass: pad a full-screen top-layer overlay so its CONTENT area is the
// band (ui::round_band) — cards sized in lv_pct and centered then stay inside
// the circle. The overlay itself still covers the whole screen (dim + touch
// swallow). No-op on rectangular screens.
void fit_overlay_to_glass(lv_obj_t* bg, const ui::ScreenProfile& screen) {
  if (!ui::is_round(screen)) return;
  const ui::Band b = ui::round_band(screen);
  lv_obj_set_style_pad_left(bg, b.x, 0);
  lv_obj_set_style_pad_right(bg, screen.width - (b.x + b.w), 0);
  lv_obj_set_style_pad_top(bg, b.y, 0);
  lv_obj_set_style_pad_bottom(bg, screen.height - (b.y + b.h), 0);
}

void on_power_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_power();
}

void on_tare_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->tare_scale();
}

void on_milk_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_milk_sheet();
}

void on_shot_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->shot_button();
}

// Kept, unbound: the "Restart display" row was removed once the RGB ghost
// raster was root-caused and fixed, but the resync machinery behind it stays
// (see settings_tab.cpp). This is the other half of re-adding the row.
[[maybe_unused]] void on_restart_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->restart_device();
}

void on_clean_lock_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->start_clean_lock();
}

void on_clean_lock_timer(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->clean_lock_tick();
}

void on_flush_clicked_home(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_manual_flush();
}

void on_backflush_open(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_backflush();
}
void on_backflush_go(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->backflush_go();
}
void on_backflush_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->backflush_cancel();
}
void on_backflush_back(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->close_backflush();
}
void on_backflush_timer(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->backflush_tick();
}

void on_flow_unit_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_flow_units();
}

void on_scan_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->start_scan();
}

void on_result_clicked(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* row = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->save_scanned(static_cast<int>(lv_obj_get_index(row)));
}

void on_forget_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->forget();
}

void on_setup_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_token_setup();
}
void on_connect_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_connection();
}
void on_token_wifi(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->start_token_setup();
}
void on_token_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}
void on_wifi_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cancel_token_setup();
}

lv_obj_t* modal_button(lv_obj_t* parent, const char* label, uint32_t color,
                       lv_event_cb_t cb, void* app) {
  lv_obj_t* b = ui::make_button(parent);
  lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, app);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, label);
  lv_obj_set_style_text_color(l, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(l, ui::font_dp(14), 0);
  lv_obj_center(l);
  return b;
}

void on_scale_scan_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->start_scale_scan();
}
void on_scale_result_clicked(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* row = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->save_scanned_scale(static_cast<int>(lv_obj_get_index(row)));
}
void on_scale_forget_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->forget_scale();
}
void on_scale_connect_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_scale_connection();
}
void on_scale_dev_setting0(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_scale_device_setting(0);
}
void on_scale_dev_setting1(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_scale_device_setting(1);
}
void on_scale_dev_setting2(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_scale_device_setting(2);
}
void on_scale_dev_setting3(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_scale_device_setting(3);
}
void on_target_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->target_adjust(-1);
}
void on_review_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->review_hold_adjust(-1);
}
void on_review_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->review_hold_adjust(+1);
}
void on_lead_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->detect_lead_in_adjust(-1);
}
void on_lead_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->detect_lead_in_adjust(+1);
}
void on_toast_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_toast();
}
void on_toast_timeout(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->dismiss_toast();
}
void on_target_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->target_adjust(+1);
}

void on_history_row(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* row = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
  const uint32_t id =
      static_cast<uint32_t>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(row)));
  app->open_shot_card(id);
}

void on_history_filter(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* btn = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
  // Button user data = year*100 + month (0 = All).
  app->set_history_filter(
      static_cast<int>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(btn))));
}

// year*100 + month (1-12) of a shot's end time, in LOCAL time — the month
// bucket the user saw the shot in.
int shot_month_key(int64_t unix_time) {
  const time_t t = static_cast<time_t>(unix_time);
  struct tm tm;
  localtime_r(&t, &tm);
  return (tm.tm_year + 1900) * 100 + tm.tm_mon + 1;
}

constexpr const char* kMonthNames[12] = {"Jan", "Feb", "Mar", "Apr",
                                         "May", "Jun", "Jul", "Aug",
                                         "Sep", "Oct", "Nov", "Dec"};

// How long "Settings restored" stays up before the reboot takes the screen.
// Without a hold the notice is painted and gone inside a frame — the reboot
// follows immediately — so the one message telling you what just happened is
// unreadable. The overlay swallows touch for its duration, which also stops a
// stray tap writing a stale setting over the freshly restored NVS.
constexpr uint32_t kRestoreHoldMs = 8000;

// Minimum time the "Backing up" / "Restoring" notice stays up. Both operations
// finish in a fraction of a second on a healthy card, so without a floor the
// whole sequence is one flash and you cannot tell what ran — or that anything
// ran at all. Holding the working notice makes the result that follows read as
// the OUTCOME of something rather than as an unexplained dialog.
constexpr uint32_t kWorkingFloorMs = 1500;

// "12 Sep 2026 08:14" — a card can outlive several firmwares, so the stamp is
// written long-form rather than in the numeric style the Stats cards use.
void format_stamp(char* out, size_t n, int64_t unix_time) {
  const time_t t = static_cast<time_t>(unix_time);
  struct tm tm;
  localtime_r(&t, &tm);
  std::snprintf(out, n, "%d %s %d %02d:%02d", tm.tm_mday, kMonthNames[tm.tm_mon],
                tm.tm_year + 1900, tm.tm_hour, tm.tm_min);
}

void on_shot_modal_close(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}

void on_hist_metric_card(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_reset_stats_modal();
}

void on_info_log_row(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_log_modal();
}

void on_log_modal_close(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}

void on_shot_delete(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_delete_shot_modal();
}

void on_delete_shot_confirm(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->confirm_delete_shot();
}

void on_delete_shot_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}

void on_backup_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_backup_modal();
}
void on_restore_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->open_restore_modal();
}
void on_backup_wifi_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_backup_include_wifi(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_backup_token_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_backup_include_token(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_backup_confirm(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->confirm_backup();
}
void on_restore_confirm(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->confirm_restore();
}
void on_backup_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}
void on_restore_hold_done(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->reboot_after_restore();
}

void on_reset_stats_confirm(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->confirm_reset_stats();
}

void on_reset_stats_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}

void on_stats_segment(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* btn = static_cast<lv_obj_t*>(lv_event_get_target(e));
  // The section is the button's position among its BUTTON siblings, so a
  // non-button child in the capsule can never shift the mapping.
  lv_obj_t* row = lv_obj_get_parent(btn);
  int section = 0;
  for (uint32_t i = 0; i < lv_obj_get_child_count(row); ++i) {
    lv_obj_t* c = lv_obj_get_child(row, static_cast<int32_t>(i));
    if (c == btn) break;
    if (lv_obj_check_type(c, &lv_button_class)) ++section;
  }
  app->select_stats_section(section);
}
void on_zoom_in(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->zoom_step(-1);  // shorter window
}
void on_zoom_out(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->zoom_step(+1);  // longer window
}

// Stats chart x-axis windows the zoom button cycles through.
struct ZoomLevel {
  uint32_t window_s;
  const char* label;
};
constexpr ZoomLevel kZooms[] = {
    {30u * 60, "30m"}, {60u * 60, "1h"},   {3u * 3600, "3h"},
    {6u * 3600, "6h"}, {12u * 3600, "12h"}, {24u * 3600, "24h"},
};
constexpr int kZoomCount = static_cast<int>(sizeof(kZooms) / sizeof(kZooms[0]));

// Brew +/- : short click steps 0.1; holding steps 0.5 snapped, throttled to ~2/s
// (LVGL's repeat fires ~10/s, which spun the value too fast).
void on_brew_step(lv_event_t* e, int dir) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  static uint32_t last_repeat = 0;
  constexpr uint32_t kRepeatMs = 500;
  switch (lv_event_get_code(e)) {
    case LV_EVENT_SHORT_CLICKED:
      app->brew_adjust(dir, /*half=*/false);
      break;
    case LV_EVENT_LONG_PRESSED:  // first coarse step when the hold begins
      last_repeat = lv_tick_get();
      app->brew_adjust(dir, /*half=*/true);
      break;
    case LV_EVENT_LONG_PRESSED_REPEAT:
      if (lv_tick_get() - last_repeat >= kRepeatMs) {
        last_repeat = lv_tick_get();
        app->brew_adjust(dir, /*half=*/true);
      }
      break;
    default:
      break;
  }
}
void on_brew_minus(lv_event_t* e) { on_brew_step(e, -1); }
void on_brew_plus(lv_event_t* e) { on_brew_step(e, +1); }
void on_boiler_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->boiler_adjust(-1);
}
void on_boiler_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->boiler_adjust(+1);
}
void on_steam_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->steam_set_enabled(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_brightness_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->brightness_adjust(-1);
}
void on_brightness_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->brightness_adjust(+1);
}

void set_brightness_label(ui::SettingsWidgets& s) {
  if (s.brightness_value == nullptr) return;  // no brightness row on this board
  char b[12];
  std::snprintf(b, sizeof(b), "%d %%", s.brightness);
  lv_label_set_text(s.brightness_value, b);
}

// (Re)fill the hour dropdown's options for the active clock format. Option
// index == hour 0-23 in BOTH formats ("12 AM" sits at index 0), so the
// selection code never maps between them.
void set_hour_dd_options(ui::SettingsWidgets& s) {
  if (s.hour_dd == nullptr) return;
  std::string opts;
  char b[8];
  for (int h = 0; h < 24; ++h) {
    if (s.clock_24h) {
      std::snprintf(b, sizeof(b), "%02d", h);
    } else {
      const int h12 = (h % 12 == 0) ? 12 : h % 12;
      std::snprintf(b, sizeof(b), "%d %s", h12, h < 12 ? "AM" : "PM");
    }
    if (h) opts += '\n';
    opts += b;
  }
  lv_dropdown_set_options(s.hour_dd, opts.c_str());
}

// Day options track the selected month's length (index = day - 1).
void set_day_dd_options(ui::SettingsWidgets& s, int days) {
  if (s.day_dd == nullptr) return;
  std::string opts;
  char b[4];
  for (int d = 1; d <= days; ++d) {
    std::snprintf(b, sizeof(b), "%d", d);
    if (d > 1) opts += '\n';
    opts += b;
  }
  lv_dropdown_set_options(s.day_dd, opts.c_str());
}

// Static option sets: minutes 00-59, month names, years 2024-2099.
void set_static_time_dd_options(ui::SettingsWidgets& s) {
  if (s.minute_dd == nullptr) return;
  std::string opts;
  char b[8];
  for (int m = 0; m < 60; ++m) {
    std::snprintf(b, sizeof(b), "%02d", m);
    if (m) opts += '\n';
    opts += b;
  }
  lv_dropdown_set_options(s.minute_dd, opts.c_str());
  opts.clear();
  for (int m = 0; m < 12; ++m) {
    if (m) opts += '\n';
    opts += kMonthNames[m];
  }
  lv_dropdown_set_options(s.month_dd, opts.c_str());
  opts.clear();
  for (int y = core::kClockBaseYear; y <= 2099; ++y) {
    std::snprintf(b, sizeof(b), "%d", y);
    if (y > core::kClockBaseYear) opts += '\n';
    opts += b;
  }
  lv_dropdown_set_options(s.year_dd, opts.c_str());
}

int days_in_month(int year, int month) {
  static const int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2) {
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return leap ? 29 : 28;
  }
  return kDays[month - 1];
}

// Time/date dropdowns: the selected index maps straight to the field value
// (hour index == hour, minute index == minute, month/day are 1-based, year is
// offset from kClockBaseYear).
int dd_selected(lv_event_t* e) {
  auto* dd = static_cast<lv_obj_t*>(lv_event_get_target(e));
  return static_cast<int>(lv_dropdown_get_selected(dd));
}
void on_hour_dd(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->hour_select(dd_selected(e));
}
void on_minute_dd(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->minute_select(dd_selected(e));
}
void on_month_dd(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->month_select(dd_selected(e));
}
void on_day_dd(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->day_select(dd_selected(e));
}
void on_year_dd(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->year_select(dd_selected(e));
}
void on_clock_mode_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_clock_24h(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_units_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_use_fahrenheit(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_drop_neg_flow_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_drop_negative_flow(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_scope_graph_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_scope_graph(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
// Long-press on Settings > Tondo > About's Firmware row: the performance overlay is a
// developer aid, so it sits behind a gesture rather than in Settings.
void on_fw_row_long_pressed(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->toggle_perf_overlay();
}
void on_click_sound_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_click_sound(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_shot_sounds_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_shot_sounds(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_grinder_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_grinder_link(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_grinder_target_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_grinder_target(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_grinder_start(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->grinder_start_shot();
}
void on_grinder_not_now(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}
void on_grinder_notice_bg(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->grinder_notice_tap(e);
}
void on_milk_sounds_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_milk_sounds(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_alert_sounds_switch(lv_event_t* e) {
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  static_cast<ui::App*>(lv_event_get_user_data(e))
      ->set_alert_sounds(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_chime_vol_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->ready_chime_vol_adjust(-1);
}
void on_chime_vol_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->ready_chime_vol_adjust(+1);
}
// Drag: track the value live in the label, but stay silent until the finger
// lifts — auditioning per drag step would machine-gun the speaker.
void on_chime_vol_slider(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sl = static_cast<lv_obj_t*>(lv_event_get_target(e));
  const bool released = lv_event_get_code(e) == LV_EVENT_RELEASED;
  app->set_ready_chime_vol(lv_slider_get_value(sl), /*audition=*/released);
}
void on_chime_mel_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_ready_melody();
}
void on_wifi_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_wifi_enabled(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_auto_connect_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_auto_connect(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_wired_paddle_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_wired_paddle(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_smooth_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_flow_smooth();
}
void on_xgrow_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_shot_window_growth();
}
void on_flush_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_flush();
}
void on_flush_delay_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_flush_delay();
}

// Auto-flush run-time choices (seconds; 0 = off). Also the pulse length for
// the Home Flush button and the backflush cycles, so the range runs long
// enough to outlast a machine's preinfusion.
constexpr int kFlushChoices[] = {0, 3, 6, 9, 15};
constexpr int kFlushCount = static_cast<int>(sizeof(kFlushChoices) / sizeof(kFlushChoices[0]));
// Cup-off -> flush pause choices (seconds).
constexpr int kFlushDelayChoices[] = {3, 6, 9, 15};
constexpr int kFlushDelayCount =
    static_cast<int>(sizeof(kFlushDelayChoices) / sizeof(kFlushDelayChoices[0]));
// Ready-chime level: a linear 0-100 scale the user drags or steps. It is NOT
// raw amplitude — sound.cpp bends it onto a dB curve so each step is an equal
// change by ear (raw amplitude would put every useful level under 40).
constexpr int kChimeVolStep = 5;

void set_chime_vol_label(ui::SettingsWidgets& s, int percent) {
  if (s.chime_vol_value == nullptr) return;
  if (percent <= 0) {
    lv_label_set_text(s.chime_vol_value, "Off");
  } else {
    char b[8];
    std::snprintf(b, sizeof(b), "%d%%", percent);
    lv_label_set_text(s.chime_vol_value, b);
  }
}

void set_chime_mel_label(ui::SettingsWidgets& s, int melody) {
  if (s.chime_mel_value == nullptr) return;
  lv_label_set_text(s.chime_mel_value,
                    melody <= 0                            ? "Off"
                    : melody == core::kReadyMelodyRandom   ? "Random"
                    : core::ready_melody_name(melody - 1));
}

// The variant a melody setting plays RIGHT NOW: Random rolls fresh each call
// (that's the point — a different tune per chime), everything else maps 1..N
// to its table. Callers guarantee melody > 0.
int melody_variant(int melody) {
  if (melody == core::kReadyMelodyRandom)
    return static_cast<int>(lv_rand(0, static_cast<uint32_t>(core::ready_melody_count()) - 1));
  return melody - 1;
}

// The delay row only matters (and only shows) while the flush itself is on.
void set_flush_label(ui::SettingsWidgets& s, int flush_s) {
  if (s.flush_value == nullptr) return;
  if (flush_s <= 0) {
    lv_label_set_text(s.flush_value, "Off");
  } else {
    char b[12];
    std::snprintf(b, sizeof(b), "%d s", flush_s);
    lv_label_set_text(s.flush_value, b);
  }
  if (s.flush_delay_row != nullptr) {
    if (flush_s > 0) {
      lv_obj_remove_flag(s.flush_delay_row, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(s.flush_delay_row, LV_OBJ_FLAG_HIDDEN);
    }
  }
}

void set_flush_delay_label(ui::SettingsWidgets& s, int delay_s) {
  if (s.flush_delay_value == nullptr) return;
  char b[12];
  std::snprintf(b, sizeof(b), "%d s", delay_s);
  lv_label_set_text(s.flush_delay_value, b);
}

// Graph smoothing levels (IDisplaySettings::flow_smooth 0..3). The kernels
// themselves live with the painters in home_tab.cpp (kSmoothLevels).
constexpr const char* kSmoothName[] = {"Off", "Light", "Medium", "Strong"};
// Round glass's fixed palette: Midnight (index 0; the palette list in
// theme.cpp is append-only, so the index is stable).
constexpr int kRoundThemeIndex = 0;
// Shot-graph X-window growth (IDisplaySettings::shot_window_growth 0..2); the
// mapping itself lives in home_tab.cpp (shot_live_mapping).
constexpr const char* kWindowGrowthName[] = {"Snap", "Smooth", "Continuous"};

// Screen-dim timeout choices (IDisplaySettings::screen_timeout_min).
constexpr int kDimMinutes[] = {0, 1, 5, 15, 30};
constexpr int kDimCount = static_cast<int>(sizeof(kDimMinutes) / sizeof(kDimMinutes[0]));
void on_dim_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_screen_timeout();
}

void set_dim_label(ui::SettingsWidgets& s) {
  if (s.dim_value == nullptr) return;
  if (s.screen_timeout_min <= 0) {
    lv_label_set_text(s.dim_value, "Off");
  } else {
    char b[12];
    std::snprintf(b, sizeof(b), "%d min", s.screen_timeout_min);
    lv_label_set_text(s.dim_value, b);
  }
}

// Idle-screen style (IDisplaySettings::screensaver_style): what the screen
// timeout shows. Order is core::IDisplaySettings::SaverStyle (the device
// splits it across two NVS keys, see Config::screensaver_style()).
//   Lion — backlight at the per-board dim floor, the lion bouncing on black
//   Dim  — backlight at the same dim floor, the live UI stays on screen (the
//          original screensaver, from before the lion existed)
//   Off  — backlight fully off (set_brightness(0) is a true off, not a minimum)
//   Clock — round glass only: the time and a drifting glass orb with the
//          machine's state, at the same dim floor (start_clock_saver)
constexpr const char* kSaverName[] = {"Lion", "Dim", "Off", "Clock"};
constexpr int kSaverCount = static_cast<int>(sizeof(kSaverName) / sizeof(kSaverName[0]));
static_assert(kSaverCount == core::IDisplaySettings::kSaverStyleCount,
              "kSaverName must follow core::IDisplaySettings::SaverStyle");
void on_saver_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_screensaver_style();
}

// Label + row visibility together: with Screen dim Off there is no timeout,
// so the style row hides (same pattern as Cleaning's Flush delay).
void sync_saver_row(ui::SettingsWidgets& s) {
  if (s.saver_value == nullptr) return;
  const int i = (s.screensaver_style >= 0 && s.screensaver_style < kSaverCount)
                    ? s.screensaver_style
                    : 0;
  lv_label_set_text(s.saver_value, kSaverName[i]);
  if (s.saver_row != nullptr) {
    if (s.screen_timeout_min <= 0)
      lv_obj_add_flag(s.saver_row, LV_OBJ_FLAG_HIDDEN);
    else
      lv_obj_remove_flag(s.saver_row, LV_OBJ_FLAG_HIDDEN);
  }
}

// Bouncing-logo palette: light tones that read on the dimmed panel; the color
// advances on each edge bounce, DVD style.
constexpr uint32_t kSaverColors[] = {0xE8E8E6, 0x2F9BF4, 0xE9B44C,
                                     0xE05A4E, 0x64C7A8, 0xB58CD9};
constexpr int kSaverColorCount =
    static_cast<int>(sizeof(kSaverColors) / sizeof(kSaverColors[0]));

void on_screensaver_timer(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->screensaver_tick();
}
void on_saver_anim_timer(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->saver_anim_tick();
}
void on_wifi_setup_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->start_wifi_setup();
}
void on_web_pin_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->new_web_pin();
}
void on_wifi_forget_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->forget_wifi();
}
void on_tz_dropdown(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* dd = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->timezone_select(lv_dropdown_get_selected(dd));
}
void on_ntp_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_ntp_enabled(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_beta_switch(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  auto* sw = static_cast<lv_obj_t*>(lv_event_get_target(e));
  app->set_beta_updates(lv_obj_has_state(sw, LV_STATE_CHECKED));
}
void on_update_check_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cycle_update_cadence();
}
void on_manual_check_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->manual_update_check();
}
void on_update_later(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dismiss_modal();
}
void on_update_skip(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->skip_update();
}
void on_update_install(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->request_install();
}

// Release notes come straight from CHANGELOG.md, which uses typographic
// characters (non-breaking hyphens, arrows, bold markers) that LVGL's fonts
// don't all carry. Map the common ones to ASCII and drop the rest, so the
// modal never shows tofu.
std::string sanitize_notes(const std::string& in) {
  std::string out;
  out.reserve(in.size());
  bool line_start = true;
  for (size_t i = 0; i < in.size();) {
    const unsigned char c = in[i];
    if (c < 0x80) {
      if (c == '*' && i + 1 < in.size() && in[i + 1] == '*') { i += 2; continue; }
      if (line_start && c == '#') {  // "### Changes" -> "Changes"
        while (i < in.size() && (in[i] == '#' || in[i] == ' ')) ++i;
        line_start = false;
        continue;
      }
      out += static_cast<char>(c);
      line_start = (c == '\n');
      ++i;
      continue;
    }
    line_start = false;
    const size_t len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
    const std::string seq = in.substr(i, len);
    if (seq == "‑" || seq == "–") out += '-';
    else if (seq == "—") out += "--";
    else if (seq == "→") out += "->";
    else if (seq == "‘" || seq == "’") out += '\'';
    else if (seq == "“" || seq == "”") out += '"';
    else if (seq == "…") out += "...";
    else if (seq == "×") out += 'x';
    // Angle quotes read as a breadcrumb separator in prose ("Settings › WiFi")
    // but the fonts are ASCII-only and render them as a box (seen on the 4.3C
    // with the v0.14.0-beta.1 notes). Anything NOT in this table passes through
    // and will box the same way — keep release notes to what's mapped here.
    else if (seq == "›") out += '>';
    else if (seq == "‹") out += '<';
    else if (seq == "•") out += '-';
    else out += seq;  // pass through (accents, degree signs — the fonts have them)
    i += len;
  }
  return out;
}
void on_wifi_setup_cancel(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->cancel_wifi_setup();
}
// Show/hide LVGL's performance monitor (FPS/CPU) on the default display. Compiled
// out when the sysmon isn't built, so the toggle just persists a no-op preference.
// LVGL parks the label bottom-right (LV_USE_PERF_MONITOR_POS), which is off the
// glass on the round panel: there it moves to the top centre, above the tray.
// (It's the only label on the system layer — LVGL's own object, no new memory.)
void apply_perf_overlay(bool on, bool round) {
#if LV_USE_PERF_MONITOR
  if (on) lv_sysmon_show_performance(nullptr);
  else lv_sysmon_hide_performance(nullptr);
  if (on && round) {
    lv_obj_t* sys = lv_layer_sys();
    for (uint32_t i = 0; i < lv_obj_get_child_count(sys); ++i) {
      lv_obj_t* c = lv_obj_get_child(sys, static_cast<int32_t>(i));
      if (lv_obj_check_type(c, &lv_label_class)) lv_obj_align(c, LV_ALIGN_TOP_MID, 0, ui::dp(30));
    }
  }
#else
  (void)on;
  (void)round;
#endif
}
// lv_menu fires VALUE_CHANGED on every page navigation; re-seed the clock steppers
// when the Device page comes into view so Hour/Minute show the current time.
void on_menu_page_changed(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->on_settings_page_shown();
}
void on_theme_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->theme_select(/*next=*/-1);
}
// Runs from lv_async_call (after the event handler returns), so it's safe to
// delete the very widget the click came from and rebuild the screen.
void theme_rebuild_cb(void* app) {
  static_cast<ui::App*>(app)->apply_pending_theme();
}

// Deferred UI rebuild after a scale is paired/forgotten (Home swaps between the
// classic and scale-aware layouts). Same lv_async_call safety as the theme path.
void layout_rebuild_cb(void* app) {
  static_cast<ui::App*>(app)->apply_layout_rebuild();
}

void set_theme_label(ui::SettingsWidgets& s) {
  if (s.theme_value != nullptr) lv_label_set_text(s.theme_value, ui::theme::name(s.theme_index));
}

// Switching the main tab (e.g. leaving Settings) commits any pending temp edit.
void on_tab_changed(lv_event_t* e) {
  auto* app = static_cast<ui::App*>(lv_event_get_user_data(e));
  app->commit_temp_edits();
  app->sync_round_backdrop();
}

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

int nearest_steam_level(float c) {
  int best = 0;
  float best_d = 1e9f;
  for (int i = 0; i < 3; ++i) {
    const float d = std::fabs(c - core::kSteamLevelsC[i]);
    if (d < best_d) { best_d = d; best = i; }
  }
  return best;
}

void set_brew_label(ui::SettingsWidgets& s, bool connected, bool f) {
  if (!connected) { lv_label_set_text(s.brew_value, "--"); return; }
  char b[16];
  std::snprintf(b, sizeof(b), "%.1f %s", ui::temp_disp(s.brew_target, f), ui::temp_unit(f));
  lv_label_set_text(s.brew_value, b);
}

void set_boiler_label(ui::SettingsWidgets& s, bool connected, bool f) {
  if (!connected) {
    lv_label_set_text(s.boiler_value, "--");
    if (s.boiler_sub) lv_label_set_text(s.boiler_sub, "");
    return;
  }
  if (!s.steam_enabled) {
    lv_label_set_text(s.boiler_value, "Off");
    if (s.boiler_sub) lv_label_set_text(s.boiler_sub, "");
    return;
  }
  char b[16];
  std::snprintf(b, sizeof(b), "Level %d", s.boiler_level + 1);
  lv_label_set_text(s.boiler_value, b);
  char t[16];
  std::snprintf(t, sizeof(t), "%.0f %s",
                ui::temp_disp(core::kSteamLevelsC[s.boiler_level], f), ui::temp_unit(f));
  if (s.boiler_sub) lv_label_set_text(s.boiler_sub, t);
}

void set_clickable(lv_obj_t* o, bool en) {
  if (o == nullptr) return;
  if (en) {
    lv_obj_remove_state(o, LV_STATE_DISABLED);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  } else {
    lv_obj_add_state(o, LV_STATE_DISABLED);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);  // DISABLED only dims; also block input
  }
}

// Whether a step is still in range (so we can grey out a stepper at its limit —
// otherwise pressing + at max gives no feedback).
bool brew_can_dec(const ui::SettingsWidgets& s) {
  return s.brew_target > core::kBrewTargetMinC + 0.001f;
}
bool brew_can_inc(const ui::SettingsWidgets& s) {
  return s.brew_target < core::kBrewTargetMaxC - 0.001f;
}
bool boiler_can_dec(const ui::SettingsWidgets& s) { return s.boiler_level > 0; }
bool boiler_can_inc(const ui::SettingsWidgets& s) { return s.boiler_level < 2; }

void set_temp_controls_enabled(ui::SettingsWidgets& s, bool connected) {
  set_clickable(s.brew_minus, connected && brew_can_dec(s));
  set_clickable(s.brew_plus, connected && brew_can_inc(s));
  set_clickable(s.steam_switch, connected);
  const bool boiler_en = connected && s.steam_enabled;  // can't set level when off
  set_clickable(s.boiler_minus, boiler_en && boiler_can_dec(s));
  set_clickable(s.boiler_plus, boiler_en && boiler_can_inc(s));
  // Round glass rows: the dial / sheet need a machine to talk to (the sheet
  // has its own On/Off, so steam-off doesn't grey its row).
  set_clickable(s.brew_open_row, connected);
  set_clickable(s.steam_open_row, connected);
}

}  // namespace

namespace ui {

App::~App() {
  stop_screensaver();  // loads the UI screen back if the saver screen is up (sim)
  if (toast_timer_ != nullptr) lv_timer_delete(toast_timer_);
  if (screensaver_timer_ != nullptr) lv_timer_delete(screensaver_timer_);
  if (clean_lock_timer_ != nullptr) lv_timer_delete(clean_lock_timer_);
  if (bf_timer_ != nullptr) lv_timer_delete(bf_timer_);
  if (home_.shot_flash_timer != nullptr) lv_timer_delete(home_.shot_flash_timer);
  if (home_.stop_flash_timer != nullptr) lv_timer_delete(home_.stop_flash_timer);
  if (home_.heat_pulse_timer != nullptr) lv_timer_delete(home_.heat_pulse_timer);
  if (home_.flow_buf != nullptr) lv_free(home_.flow_buf);
  if (home_.flow_weights != nullptr) lv_free(home_.flow_weights);
  if (home_.flow_flows != nullptr) lv_free(home_.flow_flows);
}

void App::build(core::IMachine& machine, core::IProvisioner& provisioner,
                core::IBattery& battery, core::IDisplaySettings& display,
                core::IClock& clock, core::IHistory& history, core::IScale& scale,
                core::IScaleProvisioner& scale_provisioner, core::IBrewController& brew,
                core::INetwork& network, core::ISound& sound, core::IShotStore& shots,
                const ScreenProfile& screen, core::IUpdateSource* updates,
                core::ISettingsBackup* backup) {
  machine_ = &machine;
  updates_ = updates;
  backup_ = backup;
  if (updates_ != nullptr) update_last_seq_ = updates_->check_seq();  // baseline
  shots_ = &shots;
  hist_built_count_ = -1;  // a rebuild recreates the list; force a row refill
  // Shot-record staging lives in the LVGL pool (PSRAM on device) — see the
  // member comment. Allocated once; survives rebuilds.
  if (shot_view_ == nullptr)
    shot_view_ = static_cast<core::ShotRecord*>(lv_malloc(sizeof(core::ShotRecord)));
  if (shot_capture_ == nullptr)
    shot_capture_ = static_cast<core::ShotRecord*>(lv_malloc(sizeof(core::ShotRecord)));
  provisioner_ = &provisioner;
  battery_ = &battery;
  display_ = &display;
  clock_ = &clock;
  history_ = &history;
  scale_ = &scale;
  scale_provisioner_ = &scale_provisioner;
  brew_ = &brew;
  network_ = &network;
  sound_ = &sound;
  screen_ = screen;
  // Before any widget: ui::dp/font_dp read the scale, the glass styling the
  // round flag.
  ui::set_scale(screen.scale);
  ui::set_round_glass(screen.round);
  const bool compact = is_compact(screen);
  const bool xl = is_xl(screen);
  const bool round = is_round(screen);
  const ui::Band band = ui::round_band(screen);

  // Pick the palette before any widget is colored. Round glass draws its own
  // glass colours over black and was designed on Midnight, so it has no Theme
  // row and pins that palette; the stored choice is untouched (a settings
  // backup restored onto a rectangular board still carries it).
  ui::theme::set_active(round ? kRoundThemeIndex : display_->theme());
  if (round) {
    // Labels without a font of their own inherit the screen's (modals: the
    // top layer's), which LVGL's theme sets to Montserrat — Outfit here too.
    lv_obj_set_style_text_font(lv_screen_active(), ui::font_dp(14), 0);
    lv_obj_set_style_text_font(lv_layer_top(), ui::font_dp(14), 0);
  }

  // Button-press click on audio boards. The hook is read at event time and
  // checks the cached setting, so the switch takes effect immediately.
  click_sound_on_ = display_->click_sound();
  shot_sounds_on_ = display_->shot_sounds();
  grinder_on_ = display_->grinder_link();
  grinder_target_on_ = display_->grinder_target();
  milk_sounds_on_ = display_->milk_sounds();
  alert_sounds_on_ = display_->alert_sounds();
  ready_chime_vol_ = display_->ready_chime_volume();
  ready_chime_mel_ = display_->ready_chime_melody();
  if (sound_->available()) {
    ui::set_button_press_hook([this] {
      if (click_sound_on_ && sound_ != nullptr) sound_->play(core::Cue::ButtonPress);
    });
  } else {
    ui::set_button_press_hook(nullptr);
  }

  // A rebuild (theme change) recreates everything; drop the old flash timer and
  // flow-graph canvas buffer first so we don't leak them across rebuilds
  // (lv_obj_clean deletes the widgets, but these are heap allocations we own).
  // The toast lives on lv_layer_top (never cleaned by build) and captured the
  // old theme's colors — kill it rather than carry it across.
  dismiss_toast();
  close_dial();  // the top layer survives a rebuild; the dial must not
  if (home_.shot_flash_timer != nullptr) {
    lv_timer_delete(home_.shot_flash_timer);
    home_.shot_flash_timer = nullptr;
    home_.shot_flash_count = 0;
  }
  if (home_.stop_flash_timer != nullptr) {
    lv_timer_delete(home_.stop_flash_timer);
    home_.stop_flash_timer = nullptr;
    home_.stop_flash_count = 0;
  }
  if (home_.heat_pulse_timer != nullptr) {
    lv_timer_delete(home_.heat_pulse_timer);
    home_.heat_pulse_timer = nullptr;
    // heating_ keeps its value: update_heating re-arms the pulse on the first
    // refresh after the rebuild.
  }
  if (home_.flow_buf != nullptr) {
    lv_free(home_.flow_buf);
    home_.flow_buf = nullptr;
  }
  if (home_.flow_weights != nullptr) {
    lv_free(home_.flow_weights);
    home_.flow_weights = nullptr;
  }
  if (home_.flow_flows != nullptr) {
    lv_free(home_.flow_flows);
    home_.flow_flows = nullptr;
  }

  lv_obj_t* scr = lv_screen_active();
  lv_obj_clean(scr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

  const lv_font_t* tab_font = ui::font_dp(28);  // bigger icons on every tier
  const int rail_pad = ui::dp(compact ? 4 : xl ? 12 : 8);

  lv_obj_t* tv = lv_tabview_create(scr);
  tabview_ = tv;
  lv_obj_add_event_cb(tv, on_tab_changed, LV_EVENT_VALUE_CHANGED, this);  // commit on tab exit
  lv_tabview_set_tab_bar_position(tv, compact || round ? LV_DIR_BOTTOM : LV_DIR_LEFT);
  // Round: the tab bar is the whole cap below the content band (its buttons are
  // inset to the circle below); otherwise the usual per-tier bar.
  lv_tabview_set_tab_bar_size(
      tv, round ? screen.height - (band.y + band.h) : ui::dp(compact ? 44 : xl ? 120 : 96));
  lv_obj_set_style_bg_opa(tv, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(tv, 0, 0);

  lv_obj_t* content = lv_tabview_get_content(tv);
  lv_obj_set_style_bg_color(content, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(content, LV_OPA_COVER, 0);
  // Don't switch tabs on a content swipe: it fights with scrolling a long Settings
  // page (a vertical drag would flip tabs instead of scrolling). Tabs change via the
  // rail buttons only. (Removing SCROLLABLE from the tabview content disables the
  // swipe gesture; the pages inside each tab keep their own scrolling.)
  lv_obj_remove_flag(content, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* rail = lv_tabview_get_tab_bar(tv);
  lv_obj_set_style_bg_color(rail, lv_color_hex(ui::theme::rail()), 0);
  lv_obj_set_style_bg_opa(rail, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(rail, rail_pad, 0);
  lv_obj_set_style_pad_row(rail, rail_pad, 0);
  lv_obj_set_style_pad_column(rail, rail_pad, 0);
  if (round) {
    // Round: no bar — the cap below the band is screen background, and the three
    // tab buttons sit as a centered pill row where the circle is still wide. The
    // insets keep the row's outer corners inside the glass: at 800 px the row is
    // 312 x 80 with its bottom edge 340 px below center (156^2 + 340^2 < 400^2).
    const int cap = screen.height - (band.y + band.h);
    const int row_w = ui::dp(3 * 96 + 2 * 12);
    lv_obj_set_style_bg_opa(rail, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_left(rail, (screen.width - row_w) / 2, 0);
    lv_obj_set_style_pad_right(rail, (screen.width - row_w) / 2, 0);
    lv_obj_set_style_pad_top(rail, cap * 3 / 16, 0);
    lv_obj_set_style_pad_bottom(rail, cap * 7 / 16, 0);
    lv_obj_set_style_pad_column(rail, ui::dp(12), 0);
    // The cap shows whatever is behind the tabview: the black backdrop on Home,
    // the plain theme background elsewhere (pages paint their own, below).
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
  }

  lv_obj_t* home = lv_tabview_add_tab(tv, LV_SYMBOL_HOME);
  lv_obj_t* settings = lv_tabview_add_tab(tv, LV_SYMBOL_SETTINGS);
  lv_obj_t* stats = lv_tabview_add_tab(tv, LV_SYMBOL_LIST);

  for (uint32_t i = 0; i < lv_tabview_get_tab_count(tv); ++i) {
    lv_obj_t* tb = lv_tabview_get_tab_button(tv, i);
    style_tab_button(tb, tab_font);
    // Tab buttons are the tabview's own (not ui::make_button), so give them the
    // same press feedback by hand.
    lv_obj_add_event_cb(
        tb, [](lv_event_t*) { ui::play_button_press(); }, LV_EVENT_PRESSED, nullptr);
    // Compact: the tab bar is horizontal and shares the row with the clock/battery
    // tray. Grow the buttons so they fill the bar (big touch targets) instead of
    // sitting small with dead space; the non-grow tray labels stay at the right.
    if (compact || round) lv_obj_set_flex_grow(tb, 1);
    if (round) {
      // Liquid glass: unselected tabs are bare white glyphs on the dock; the
      // selected one sits in a brighter glass bubble (see ui::glass kBright).
      lv_obj_set_style_radius(tb, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_text_color(tb, lv_color_hex(0xFFFFFF), 0);
      lv_obj_set_style_text_opa(tb, 185, 0);
      // Thin-line icons (ui::icon) instead of LVGL's heavier symbols.
      static const char* const kTabIcons[] = {ui::icon::kHome, ui::icon::kSettings,
                                              ui::icon::kStats};
      if (i < sizeof(kTabIcons) / sizeof(kTabIcons[0]))
        lv_tabview_rename_tab(tv, i, kTabIcons[i]);
      lv_obj_set_style_text_font(tb, &font_lucide_28, 0);
      lv_obj_set_style_text_opa(tb, LV_OPA_COVER, LV_STATE_CHECKED);
      lv_obj_set_style_text_color(tb, lv_color_hex(0xFFFFFF), LV_STATE_CHECKED);
      lv_obj_set_style_bg_color(tb, lv_color_hex(0xFFFFFF), LV_STATE_CHECKED);
      lv_obj_set_style_bg_opa(tb, 72, LV_STATE_CHECKED);
      lv_obj_set_style_border_color(tb, lv_color_hex(0xFFFFFF), LV_STATE_CHECKED);
      lv_obj_set_style_border_width(tb, ui::dp(2), LV_STATE_CHECKED);
      lv_obj_set_style_border_opa(tb, 120, LV_STATE_CHECKED);
      // All the way round: the theme's selected-tab style limits the border to
      // the BOTTOM side (its underline indicator), which on the pill drew a
      // line along the bottom edge only.
      lv_obj_set_style_border_side(tb, LV_BORDER_SIDE_FULL, LV_STATE_CHECKED);
    }
  }

  // Round: each tab lays out in the content band, not the full square — the
  // page stays full-size (so the tabview's paging is untouched) and the builders
  // get a band-sized body instead. Their tier checks already use the band (see
  // ui::layout_width), so the 800 panel builds the 640x480 wide layout.
  auto band_body = [&](lv_obj_t* page) -> lv_obj_t* {
    if (!round) return page;
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_t* body = lv_obj_create(page);
    lv_obj_remove_style_all(body);
    lv_obj_set_pos(body, band.x, band.y);
    lv_obj_set_size(body, band.w, band.h);
    return body;
  };
  const bool scale_on =
      scale_provisioner_ != nullptr && !scale_provisioner_->saved_name().empty();
  // ...except the liquid-glass Home, which is designed for the whole circle
  // and takes the full page (build_round_home).
  if (!round) home = band_body(home);
  if (round) {
    // Settings: a column narrower and taller than the band — every row is a
    // pill, and at 520 px wide the pills stay inside the circle from just
    // under the tray down to the dock (at 800: x 140..660, y 116..640).
    lv_obj_remove_flag(settings, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(settings, 0, 0);
    lv_obj_t* body = lv_obj_create(settings);
    lv_obj_remove_style_all(body);
    lv_obj_set_pos(body, (screen.width - ui::dp(520)) / 2, ui::dp(116));
    lv_obj_set_size(body, ui::dp(520), band.y + band.h - ui::dp(116));  // page = band bottom
    settings = body;
  } else {
    settings = band_body(settings);
  }
  // Stats on round glass is built for the whole circle too (the chart window
  // is wider than the band).
  if (!round) stats = band_body(stats);
  glass_bodies_[0] = round ? settings : nullptr;
  glass_bodies_[1] = round ? stats : nullptr;

  build_home_tab(home, screen, scale_on, home_);
  // Every layout except large-no-scale drops the top bar and moves clock/battery to
  // a tray (visible on every tab). Compact -> a horizontal tray on the bottom tab
  // bar; large scale-aware -> the side rail (tabs spread via SPACE_BETWEEN so the
  // tray anchors the bottom, not a void). Must precede update_home, which populates
  // home_.clock_label / battery_label.
  if (round) {
    // Round: clock / WiFi / battery as one centered row in the cap above the
    // band, floating over every tab (a child of the screen, not of a page).
    ui::build_round_tray(scr, band.y, ui::font_dp(16), home_);
    // The tab dock: one glass capsule behind the three tab buttons, INSIDE the
    // tab bar (so it hides with the tabview under a modal or sheet). The
    // tabview finds its buttons by class, not index, so a plain object at
    // index 0 is ignored by it — the same trick the rail trays use. Placed
    // out of the bar's flex layout, around the buttons' row (x/y are relative
    // to the bar's content box, i.e. inside its padding).
    const int cap = screen.height - (band.y + band.h);
    const int row_w = ui::dp(3 * 96 + 2 * 12);
    const int inset = ui::dp(8);
    lv_obj_t* dock = ui::glass::make_panel(rail, LV_RADIUS_CIRCLE, ui::glass::Tone::kClear);
    lv_obj_add_flag(dock, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_size(dock, row_w + 2 * inset, cap * 6 / 16 + 2 * inset);
    lv_obj_set_pos(dock, -inset, -inset);
    lv_obj_move_to_index(dock, 0);
  } else if (compact) {
    ui::build_bottom_tray(rail, ui::font_dp(14), home_);
  } else {
    lv_obj_set_flex_align(rail, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    // Font 16 (not 20) so a 2-digit 12h clock ("12:55 PM") + "100%" battery fit the
    // narrow rail without clipping (font metrics differ on-device vs sim).
    ui::build_rail_tray(rail, ui::font_dp(16), home_);
  }
  sync_round_backdrop();
  if (home_.round_glass) {
    lv_obj_add_event_cb(
        home_.brew_value,
        [](lv_event_t* e) { static_cast<ui::App*>(lv_event_get_user_data(e))->open_brew_dial(); },
        LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(
        home_.rg_steam_capsule,
        [](lv_event_t* e) {
          static_cast<ui::App*>(lv_event_get_user_data(e))->open_steam_sheet();
        },
        LV_EVENT_CLICKED, this);
  }
  lv_obj_add_event_cb(home_.power_btn, on_power_clicked, LV_EVENT_CLICKED, this);
  if (home_.tare_btn != nullptr)
    lv_obj_add_event_cb(home_.tare_btn, on_tare_clicked, LV_EVENT_CLICKED, this);
  if (home_.milk_btn != nullptr)
    lv_obj_add_event_cb(home_.milk_btn, on_milk_clicked, LV_EVENT_CLICKED, this);
  if (home_.scale_connect_btn != nullptr)  // in-card connect toggle (sleep/wake)
    lv_obj_add_event_cb(home_.scale_connect_btn, on_scale_connect_clicked,
                        LV_EVENT_CLICKED, this);
  if (home_.flush_btn != nullptr)  // manual group flush (large layouts)
    lv_obj_add_event_cb(home_.flush_btn, on_flush_clicked_home, LV_EVENT_CLICKED, this);
  if (home_.shot_btn != nullptr)
    lv_obj_add_event_cb(home_.shot_btn, on_shot_clicked, LV_EVENT_CLICKED, this);
  if (home_.flow_unit_btn != nullptr)
    lv_obj_add_event_cb(home_.flow_unit_btn, on_flow_unit_clicked, LV_EVENT_CLICKED, this);
  // Inline set-point steppers (large screens): reuse the Settings handlers so Home
  // edits flow through the same brew_adjust/boiler_adjust + deferred-commit path.
  if (home_.brew_minus != nullptr) {
    lv_obj_add_event_cb(home_.brew_minus, on_brew_minus, LV_EVENT_ALL, this);
    lv_obj_add_event_cb(home_.brew_plus, on_brew_plus, LV_EVENT_ALL, this);
    lv_obj_add_event_cb(home_.boiler_minus, on_boiler_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(home_.boiler_plus, on_boiler_plus, LV_EVENT_CLICKED, this);
  }
  // Home weight-target steppers (scale panel) reuse the Settings target handlers.
  if (home_.target_minus != nullptr) {
    lv_obj_add_event_cb(home_.target_minus, on_target_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(home_.target_plus, on_target_plus, LV_EVENT_CLICKED, this);
  }
  battery_state_ = battery_->battery();
  {
    const core::MachineSnapshot msnap = machine_->snapshot();
    update_heating(msnap);
    update_home(home_, msnap, battery_state_, clock_->now(),
                clock_->use_24h(), display_->use_fahrenheit(), scale_->snapshot(),
                scale_->features(), scale_connect_enabled(), brew_->snapshot(),
                net_status(), heating_);
  }
  update_battery_runtime(battery_state_);

  build_settings_tab(settings, screen, display_->supports_brightness(),
                     sound_->available(), brew_->snapshot().paddle_hw,
                     backup_ != nullptr, settings_);
  if (settings_.backup_btn != nullptr)
    lv_obj_add_event_cb(settings_.backup_btn, on_backup_clicked, LV_EVENT_CLICKED, this);
  if (settings_.restore_btn != nullptr)
    lv_obj_add_event_cb(settings_.restore_btn, on_restore_clicked, LV_EVENT_CLICKED, this);
  // lv_menu handles page navigation (root <-> Micra/Scale/Device) itself.
  // Micra connection:
  lv_obj_add_event_cb(settings_.scan_btn, on_scan_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.setup_btn, on_setup_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.connect_btn, on_connect_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.forget_btn, on_forget_clicked, LV_EVENT_CLICKED, this);
  // Scale connection + target:
  lv_obj_add_event_cb(settings_.scale_scan_btn, on_scale_scan_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.scale_connect_btn, on_scale_connect_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.scale_forget_btn, on_scale_forget_clicked, LV_EVENT_CLICKED, this);
  // "On the scale" group: the connect prompt shares the link toggle; the value
  // buttons cycle their descriptor slot (one handler per fixed slot).
  if (settings_.scale_dev_connect_btn != nullptr)
    lv_obj_add_event_cb(settings_.scale_dev_connect_btn, on_scale_connect_clicked,
                        LV_EVENT_CLICKED, this);
  static constexpr lv_event_cb_t kDevSettingCbs[core::kMaxScaleSettings] = {
      on_scale_dev_setting0, on_scale_dev_setting1, on_scale_dev_setting2,
      on_scale_dev_setting3};
  for (int i = 0; i < core::kMaxScaleSettings; ++i) {
    if (settings_.scale_dev_btns[i] != nullptr)
      lv_obj_add_event_cb(settings_.scale_dev_btns[i], kDevSettingCbs[i],
                          LV_EVENT_CLICKED, this);
  }
  lv_obj_add_event_cb(settings_.target_minus, on_target_minus, LV_EVENT_CLICKED, this);
  if (settings_.review_minus != nullptr) {
    lv_obj_add_event_cb(settings_.review_minus, on_review_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.review_plus, on_review_plus, LV_EVENT_CLICKED, this);
  }
  if (settings_.lead_minus != nullptr) {
    lv_obj_add_event_cb(settings_.lead_minus, on_lead_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.lead_plus, on_lead_plus, LV_EVENT_CLICKED, this);
  }
  if (settings_.smooth_btn != nullptr) {
    const int level = display_ != nullptr ? display_->flow_smooth() : 1;
    if (settings_.smooth_value != nullptr)
      lv_label_set_text(settings_.smooth_value, kSmoothName[level & 3]);
    ui::set_shot_smoothing(home_, level & 3);
    lv_obj_add_event_cb(settings_.smooth_btn, on_smooth_clicked, LV_EVENT_CLICKED, this);
  }
  if (settings_.xgrow_btn != nullptr) {
    int mode = display_ != nullptr ? display_->shot_window_growth() : 2;
    if (mode < 0 || mode > 2) mode = 2;
    if (settings_.xgrow_value != nullptr)
      lv_label_set_text(settings_.xgrow_value, kWindowGrowthName[mode]);
    ui::set_shot_window_growth(home_, mode);
    lv_obj_add_event_cb(settings_.xgrow_btn, on_xgrow_clicked, LV_EVENT_CLICKED, this);
  }
  lv_obj_add_event_cb(settings_.target_plus, on_target_plus, LV_EVENT_CLICKED, this);
  if (settings_.brew_minus != nullptr) {  // steppers (every layout but round glass)
    lv_obj_add_event_cb(settings_.brew_minus, on_brew_minus, LV_EVENT_ALL, this);
    lv_obj_add_event_cb(settings_.brew_plus, on_brew_plus, LV_EVENT_ALL, this);
    lv_obj_add_event_cb(settings_.boiler_minus, on_boiler_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.boiler_plus, on_boiler_plus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.steam_switch, on_steam_switch, LV_EVENT_VALUE_CHANGED, this);
  }
  // Round glass: the Controls rows open Home's own dial / steam sheet.
  if (settings_.brew_open_row != nullptr)
    lv_obj_add_event_cb(
        settings_.brew_open_row,
        [](lv_event_t* e) { static_cast<ui::App*>(lv_event_get_user_data(e))->open_brew_dial(); },
        LV_EVENT_CLICKED, this);
  if (settings_.steam_open_row != nullptr)
    lv_obj_add_event_cb(
        settings_.steam_open_row,
        [](lv_event_t* e) {
          static_cast<ui::App*>(lv_event_get_user_data(e))->open_steam_sheet();
        },
        LV_EVENT_CLICKED, this);
  if (settings_.brightness_minus != nullptr) {  // absent on boards that can't dim
    lv_obj_add_event_cb(settings_.brightness_minus, on_brightness_minus, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.brightness_plus, on_brightness_plus, LV_EVENT_CLICKED, this);
  }
  if (settings_.dim_btn != nullptr)
    lv_obj_add_event_cb(settings_.dim_btn, on_dim_clicked, LV_EVENT_CLICKED, this);
  if (settings_.saver_btn != nullptr)
    lv_obj_add_event_cb(settings_.saver_btn, on_saver_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.hour_dd, on_hour_dd, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.minute_dd, on_minute_dd, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.month_dd, on_month_dd, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.day_dd, on_day_dd, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.year_dd, on_year_dd, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.clock_mode_switch, on_clock_mode_switch,
                      LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.units_switch, on_units_switch, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.drop_neg_flow_switch, on_drop_neg_flow_switch,
                      LV_EVENT_VALUE_CHANGED, this);
  if (settings_.scope_graph_switch != nullptr)  // not on round glass
    lv_obj_add_event_cb(settings_.scope_graph_switch, on_scope_graph_switch,
                        LV_EVENT_VALUE_CHANGED, this);
  if (settings_.clean_lock_btn != nullptr)
    lv_obj_add_event_cb(settings_.clean_lock_btn, on_clean_lock_clicked, LV_EVENT_CLICKED,
                        this);
  if (settings_.auto_connect_switch != nullptr) {
    if (provisioner_ != nullptr && provisioner_->auto_connect())
      lv_obj_add_state(settings_.auto_connect_switch, LV_STATE_CHECKED);
    lv_obj_add_event_cb(settings_.auto_connect_switch, on_auto_connect_switch,
                        LV_EVENT_VALUE_CHANGED, this);
  }
  if (settings_.wired_paddle_switch != nullptr) {  // paddle-capable boards only
    if (brew_ != nullptr && brew_->snapshot().wired_setting)
      lv_obj_add_state(settings_.wired_paddle_switch, LV_STATE_CHECKED);
    lv_obj_add_event_cb(settings_.wired_paddle_switch, on_wired_paddle_switch,
                        LV_EVENT_VALUE_CHANGED, this);
  }
  if (settings_.flush_btn != nullptr) {  // paddle-capable boards only
    set_flush_label(settings_, brew_ != nullptr ? brew_->snapshot().flush_s : 0);
    lv_obj_add_event_cb(settings_.flush_btn, on_flush_clicked, LV_EVENT_CLICKED, this);
  }
  if (settings_.flush_delay_btn != nullptr) {
    set_flush_delay_label(settings_, brew_ != nullptr ? brew_->snapshot().flush_delay_s : 3);
    lv_obj_add_event_cb(settings_.flush_delay_btn, on_flush_delay_clicked,
                        LV_EVENT_CLICKED, this);
  }
  if (settings_.backflush_btn != nullptr)  // paddle-capable boards only
    lv_obj_add_event_cb(settings_.backflush_btn, on_backflush_open, LV_EVENT_CLICKED, this);
  if (settings_.click_sound_switch != nullptr) {
    if (click_sound_on_) lv_obj_add_state(settings_.click_sound_switch, LV_STATE_CHECKED);
    lv_obj_add_event_cb(settings_.click_sound_switch, on_click_sound_switch,
                        LV_EVENT_VALUE_CHANGED, this);
  }
  {
    const struct {
      lv_obj_t* sw;
      bool on;
      lv_event_cb_t cb;
    } kEventSwitches[] = {
        {settings_.shot_sounds_switch, shot_sounds_on_, on_shot_sounds_switch},
        {settings_.milk_sounds_switch, milk_sounds_on_, on_milk_sounds_switch},
        {settings_.alert_sounds_switch, alert_sounds_on_, on_alert_sounds_switch},
        {settings_.grinder_switch, grinder_on_, on_grinder_switch},
        {settings_.grinder_target_switch, grinder_target_on_, on_grinder_target_switch},
    };
    for (const auto& s : kEventSwitches) {
      if (s.sw == nullptr) continue;  // the sound ones: audio boards only
      if (s.on) lv_obj_add_state(s.sw, LV_STATE_CHECKED);
      lv_obj_add_event_cb(s.sw, s.cb, LV_EVENT_VALUE_CHANGED, this);
    }
  }
  if (settings_.chime_mel_btn != nullptr) {  // audio boards only
    set_chime_mel_label(settings_, ready_chime_mel_);
    lv_obj_add_event_cb(settings_.chime_mel_btn, on_chime_mel_clicked,
                        LV_EVENT_CLICKED, this);
  }
  if (settings_.chime_vol_slider != nullptr) {  // audio boards only
    lv_slider_set_value(settings_.chime_vol_slider, ready_chime_vol_, LV_ANIM_OFF);
    set_chime_vol_label(settings_, ready_chime_vol_);
    lv_obj_add_event_cb(settings_.chime_vol_minus, on_chime_vol_minus,
                        LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(settings_.chime_vol_plus, on_chime_vol_plus,
                        LV_EVENT_CLICKED, this);
    // VALUE_CHANGED tracks the drag; RELEASED is what auditions the result.
    lv_obj_add_event_cb(settings_.chime_vol_slider, on_chime_vol_slider,
                        LV_EVENT_VALUE_CHANGED, this);
    lv_obj_add_event_cb(settings_.chime_vol_slider, on_chime_vol_slider,
                        LV_EVENT_RELEASED, this);
  }
  if (settings_.theme_btn != nullptr)
    lv_obj_add_event_cb(settings_.theme_btn, on_theme_clicked, LV_EVENT_CLICKED, this);
  // WiFi (Device section):
  lv_obj_add_event_cb(settings_.wifi_switch, on_wifi_switch, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.wifi_setup_btn, on_wifi_setup_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.wifi_forget_btn, on_wifi_forget_clicked, LV_EVENT_CLICKED, this);
  if (settings_.web_pin_btn != nullptr)
    lv_obj_add_event_cb(settings_.web_pin_btn, on_web_pin_clicked, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(settings_.tz_dropdown, on_tz_dropdown, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.ntp_switch, on_ntp_switch, LV_EVENT_VALUE_CHANGED, this);
  if (settings_.update_check_btn != nullptr)
    lv_obj_add_event_cb(settings_.update_check_btn, on_update_check_clicked,
                        LV_EVENT_CLICKED, this);
  if (settings_.beta_switch != nullptr)
    lv_obj_add_event_cb(settings_.beta_switch, on_beta_switch,
                        LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(settings_.menu, on_menu_page_changed, LV_EVENT_VALUE_CHANGED, this);

  build_stats_tab(stats, screen, stats_);
  // Round: Settings and Stats become dark glass over the black backdrop.
  ui::glass::glassify_tree(glass_bodies_[0]);
  ui::glass::glassify_tree(glass_bodies_[1]);
  for (int i = 0; i < kStatsCount; ++i) {
    lv_obj_add_event_cb(stats_.seg[i], on_stats_segment, LV_EVENT_CLICKED, this);
  }
  lv_obj_add_event_cb(stats_.zoom_in, on_zoom_in, LV_EVENT_CLICKED, this);
  lv_obj_add_event_cb(stats_.zoom_out, on_zoom_out, LV_EVENT_CLICKED, this);
  // (History month-filter buttons are created dynamically in
  // update_history_view and wired there.)
  for (lv_obj_t* c : stats_.hist_metric_cards) {
    if (c != nullptr)
      lv_obj_add_event_cb(c, on_hist_metric_card, LV_EVENT_CLICKED, this);
  }
  // Settings > Tondo > About (it was Stats > Info until 2026-12-18).
  if (settings_.about_log_row != nullptr)
    lv_obj_add_event_cb(settings_.about_log_row, on_info_log_row, LV_EVENT_CLICKED, this);
  // No battery circuit (the 3.4C): the Runtime row would only ever say "USB
  // power", so it goes.
  if (!battery_state_.hw && settings_.about_val[kAboutRuntime] != nullptr)
    lv_obj_add_flag(lv_obj_get_parent(settings_.about_val[kAboutRuntime]), LV_OBJ_FLAG_HIDDEN);
  // The performance overlay (LVGL FPS/CPU) toggles on a long-press of the
  // Firmware row — a developer aid kept out of the rows themselves.
  if (settings_.about_fw_row != nullptr) {
    lv_obj_add_flag(settings_.about_fw_row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(settings_.about_fw_row, on_fw_row_long_pressed,
                        LV_EVENT_LONG_PRESSED, this);
  }
  if (settings_.about_update_row != nullptr) {
    if (updates_ != nullptr)
      lv_obj_add_event_cb(settings_.about_update_row, on_manual_check_clicked,
                          LV_EVENT_CLICKED, this);
    else
      lv_obj_add_flag(settings_.about_update_row, LV_OBJ_FLAG_HIDDEN);
  }

  if (brew_ != nullptr) {
    const core::BrewSnapshot b = brew_->snapshot();
    settings_.target_g = b.target_weight_g;
    settings_.review_hold_s = b.review_hold_s;
    settings_.detect_lead_in_s = b.detect_lead_in_s;
  }
  update_settings_view();
  update_temp_panels(machine_->snapshot());

  settings_.brightness = display_->brightness();
  set_brightness_label(settings_);
  settings_.screen_timeout_min = display_->screen_timeout_min();
  set_dim_label(settings_);
  settings_.screensaver_style = display_->screensaver_style();
  // A Clock choice restored onto a rectangular board (settings backups
  // travel) falls back to the default artwork there.
  if (settings_.screensaver_style == core::IDisplaySettings::kSaverClock &&
      !ui::is_round(screen_))
    settings_.screensaver_style = core::IDisplaySettings::kSaverLion;
  sync_saver_row(settings_);
  // Idle-dim poll. Created once (build() reruns on theme rebuilds; the timer
  // isn't part of the widget tree, so it survives them).
  if (screensaver_timer_ == nullptr)
    screensaver_timer_ = lv_timer_create(on_screensaver_timer, 250, this);
  settings_.clock_24h = clock_->use_24h();
  if (settings_.clock_24h) lv_obj_add_state(settings_.clock_mode_switch, LV_STATE_CHECKED);
  if (display_->use_fahrenheit()) lv_obj_add_state(settings_.units_switch, LV_STATE_CHECKED);
  const bool drop_neg = display_->drop_negative_flow();
  if (drop_neg) lv_obj_add_state(settings_.drop_neg_flow_switch, LV_STATE_CHECKED);
  home_.flow_drop_negative = drop_neg;
  const bool scope = display_->scope_graph();
  if (scope && settings_.scope_graph_switch != nullptr)
    lv_obj_add_state(settings_.scope_graph_switch, LV_STATE_CHECKED);
  home_.flow_scope_mode = scope;
  // Match the saved preference (LVGL auto-shows the overlay at init).
  apply_perf_overlay(display_->perf_overlay(), round);
  if (network_ != nullptr) {
    if (network_->enabled()) lv_obj_add_state(settings_.wifi_switch, LV_STATE_CHECKED);
    if (network_->ntp_enabled()) lv_obj_add_state(settings_.ntp_switch, LV_STATE_CHECKED);
    if (updates_ != nullptr) {
      static const char* kCadence[] = {"Off", "On boot", "Daily", "Hourly"};
      const int m = updates_->check_cadence();
      lv_label_set_text(settings_.update_check_value,
                        kCadence[(m >= 0 && m <= 3) ? m : 1]);
      if (updates_->beta_channel())
        lv_obj_add_state(settings_.beta_switch, LV_STATE_CHECKED);
      sync_beta_row();
    } else {
      lv_obj_add_flag(settings_.update_check_row, LV_OBJ_FLAG_HIDDEN);
      if (settings_.beta_row != nullptr)
        lv_obj_add_flag(settings_.beta_row, LV_OBJ_FLAG_HIDDEN);
    }
    // Select the dropdown row whose POSIX string matches the saved timezone.
    const char* tz = network_->timezone();
    for (int i = 0; i < ui::kTimezoneCount; ++i) {
      if (std::strcmp(tz, ui::kTimezones[i].posix) == 0) {
        lv_dropdown_set_selected(settings_.tz_dropdown, i);
        break;
      }
    }
  }
  ui::apply_flow_xaxis_labels(home_);  // initial x-axis label set (no plot reset)
  seed_time_controls();
  sync_time_rows();

  settings_.theme_index = ui::theme::active_index();
  set_theme_label(settings_);
}

void App::update_heating(const core::MachineSnapshot& state) {
  heating_ = core::derive_heating(state, heating_);
  ui::set_heating_pulse(home_, heating_);  // idempotent; re-arms after rebuild
  // Fed on every refresh whether or not the chime is enabled, so the latch
  // always reflects the machine rather than the setting: enabling it on an
  // already-warm machine stays silent instead of firing a warm-up that
  // finished an hour ago.
  const bool ready = ready_chime_.update(state, heating_);
  if (steam_ready_.update(state, heating_, ready)) play_cue(core::Cue::SteamReady);
  if (ready && ready_chime_vol_ > 0 && ready_chime_mel_ > 0 && sound_ != nullptr)
    sound_->play(core::ready_melody_playback(melody_variant(ready_chime_mel_),
                                             ready_chime_vol_));
  // The same moment on the glass, chime or not: plenty of owners never hear
  // the speaker from across the kitchen, or keep it off.
  if (ready) start_ready_alert();
  ready_alert_poll(state);
}

void App::refresh() {
  if (machine_ != nullptr) {
    const core::MachineSnapshot snap = machine_->snapshot();
    if (battery_ != nullptr) {
      battery_state_ = battery_->battery();
      update_heating(snap);
      update_home(home_, snap, battery_state_, clock_->now(), clock_->use_24h(),
                  display_->use_fahrenheit(), scale_->snapshot(), scale_->features(),
                  scale_connect_enabled(), brew_->snapshot(), net_status(), heating_);
      update_battery_runtime(battery_state_);

      // Critically-low pack (on battery, sustained) -> hand off to deep sleep.
      if (batt_low_handler_ && battery_state_.present &&
          battery_state_.volts > 0.0f && battery_state_.volts <= batt_cutoff_volts_) {
        if (++batt_low_count_ >= 6) {  // ~3 s at the 500 ms refresh -> not a transient sag
          batt_low_count_ = 0;
          batt_low_handler_();
        }
      } else {
        batt_low_count_ = 0;
      }
    }
    update_temp_panels(snap);

    // Machine seen in configuration/pairing mode (e.g. left there after setting up
    // a token): it can't be used until restarted. Nudge the user once per event
    // instead of silently looping on "Disconnected".
    if (snap.config_mode_seq != config_mode_seen_) {
      config_mode_seen_ = snap.config_mode_seq;
      show_toast("Machine is in pairing mode. Restart it (power off/on) to connect.");
    }

    // WiFi token portal: close it once the token verifies (Connected). A bad
    // token leaves the link in NeedsToken with the portal still up, so the user
    // can paste a corrected token and resubmit; the AP's safety timeout covers a
    // walk-away (we close the modal if the portal ends on its own).
    if (wifi_setup_shown_) {
      if (snap.link == core::Link::Connected) {
        if (provisioner_ != nullptr) provisioner_->stop_token_setup();
        close_modal();
        if (tabview_ != nullptr) lv_tabview_set_active(tabview_, 0, LV_ANIM_ON);  // Home
      } else if (provisioner_ != nullptr && !provisioner_->token_setup_active()) {
        close_modal();  // portal ended on its own (safety timeout)
      }
    }

    // WiFi credential portal: once the station connects with the entered network,
    // close the instructions modal and return to Home. A failed attempt reopens
    // the AP (Network handles that), so the modal stays up for a retry.
    if (wifi_portal_shown_ && network_ != nullptr &&
        network_->status() == core::NetState::Connected) {
      wifi_portal_shown_ = false;
      close_modal();
      if (tabview_ != nullptr) lv_tabview_set_active(tabview_, 0, LV_ANIM_ON);  // Home
    }
  }
  update_settings_view();
  if (tabview_ != nullptr && lv_tabview_get_tab_active(tabview_) == 2) {
    update_stats_view();  // only while the Stats tab is showing
  }
  update_result_poll();  // surface a finished update check (notice / "up to date")
  backup_result_poll();  // ...and a finished settings backup/restore
  scale_battery_poll();  // ...and a scale battery that has run low
  link_sounds_poll();    // ...and the scale or the machine coming and going
  milk_poll();           // the Milk sheet closes itself on a shot or when left
  grinder_poll();        // the grinder notice's upkeep (before remote_poll opens one)
  remote_poll();         // the phone page: apply what it posted, publish state
  // Round glass: keep rows built after the tab (scan results, history list,
  // modal content) glassy. Last, so rows this tick's updates just added are
  // converted before they are ever drawn opaque. Cheap: only still-opaque
  // fills are touched.
  if (ui::is_round(screen_) && tabview_ != nullptr) {
    const uint32_t tab = lv_tabview_get_tab_active(tabview_);
    if (tab == 1 || tab == 2) ui::glass::glassify_tree(glass_bodies_[tab - 1]);
    ui::glass::glassify_tree(modal_);
    ui::glass::glassify_tree(bf_overlay_);
  }
}

// A press updates the local value AND writes it to the machine right away (the
// link coalesces rapid writes via an atomic, so this isn't BLE spam). "dirty" is
// held until the machine confirms the new value (update_temp_panels) so the
// displayed set-point doesn't flicker back during the write round-trip.
void App::brew_adjust(int dir, bool half) {
  float v = settings_.brew_target;
  if (half) {  // long-press: snap to the next 0.5 grid point in the direction
    v = (dir > 0) ? std::ceil((v + 0.01f) / 0.5f) * 0.5f
                  : std::floor((v - 0.01f) / 0.5f) * 0.5f;
  } else {
    v += dir * 0.1f;
  }
  settings_.brew_target = clampf(v, core::kBrewTargetMinC, core::kBrewTargetMaxC);
  settings_.brew_dirty = true;
  set_brew_label(settings_, true, display_->use_fahrenheit());
  set_temp_controls_enabled(settings_, true);  // re-grey at the new extreme
  sync_home_setpoints(true);
  if (machine_ != nullptr) machine_->set_brew_target(settings_.brew_target);
}

void App::boiler_adjust(int dir) {
  int lvl = settings_.boiler_level + dir;
  lvl = lvl < 0 ? 0 : (lvl > 2 ? 2 : lvl);
  settings_.boiler_level = lvl;
  settings_.boiler_dirty = true;
  set_boiler_label(settings_, true, display_->use_fahrenheit());
  set_temp_controls_enabled(settings_, true);  // re-grey at level 1/3
  sync_home_setpoints(true);
  if (machine_ != nullptr) machine_->set_steam_target(core::kSteamLevelsC[lvl]);
}

void App::steam_set_enabled(bool on) {
  settings_.steam_enabled = on;
  settings_.steam_enable_dirty = true;  // hold until the machine confirms
  set_boiler_label(settings_, true, display_->use_fahrenheit());    // reflect Off / level
  set_temp_controls_enabled(settings_, true);
  sync_home_setpoints(true);
  if (machine_ != nullptr) machine_->set_steam_enabled(on);  // immediate (single toggle)
}

// Mirror the editable set-points onto the Home tab's inline steppers (large
// screens; no-op on compact, where Home has no steppers and update_home owns the
// labels). Same dirty-aware source as the Settings labels, so an edit shows on
// both tabs and the deferred commit still applies on tab exit.
void App::sync_home_setpoints(bool connected) {
  if (home_.brew_minus == nullptr) return;  // compact: no Home steppers
  const bool steam = settings_.steam_enabled;

  const bool f = display_->use_fahrenheit();
  // The large scale-aware panels sit the set point between [-]/[+], so they drop
  // the unit ("93.0°") to fit; the no-scale layout has room for "93.0 °C".
  const bool panel = home_.micra_status_label != nullptr;
  char b[16];
  if (!connected) {
    ui::set_text(home_.brew_set, "--");
  } else if (panel) {
    std::snprintf(b, sizeof(b), "%.1f°", ui::temp_disp(settings_.brew_target, f));
    ui::set_text(home_.brew_set, b);
  } else {
    std::snprintf(b, sizeof(b), "%.1f %s", ui::temp_disp(settings_.brew_target, f),
                  ui::temp_unit(f));
    ui::set_text(home_.brew_set, b);
  }
  if (!connected) {
    ui::set_text(home_.boiler_set, "--");
  } else if (!steam) {
    ui::set_text(home_.boiler_set, "Off");
  } else {
    std::snprintf(b, sizeof(b), panel ? "%.0f°" : "%.0f %s",
                  ui::temp_disp(core::kSteamLevelsC[settings_.boiler_level], f),
                  ui::temp_unit(f));
    ui::set_text(home_.boiler_set, b);
  }

  set_clickable(home_.brew_minus, connected && brew_can_dec(settings_));
  set_clickable(home_.brew_plus, connected && brew_can_inc(settings_));
  set_clickable(home_.boiler_minus, connected && steam && boiler_can_dec(settings_));
  set_clickable(home_.boiler_plus, connected && steam && boiler_can_inc(settings_));
}

void App::brightness_adjust(int dir) {
  int b = settings_.brightness + dir * 10;
  if (b < 10) b = 10;  // never fully dark (can't see to turn it back up)
  if (b > 100) b = 100;
  settings_.brightness = b;
  set_brightness_label(settings_);
  if (display_ != nullptr) display_->set_brightness(b);  // live + persisted
}

void App::seed_time_controls() {
  if (clock_ == nullptr || settings_.hour_dd == nullptr) return;
  const core::WallTime t = clock_->now();
  settings_.set_hour = t.valid ? t.hour : 12;
  settings_.set_minute = t.valid ? t.minute : 0;
  if (t.date_valid) {
    settings_.set_year = t.year;
    settings_.set_month = t.month;
    settings_.set_day = t.day;
  }  // else keep the SettingsWidgets seed defaults — a plausible starting point
  // Rebuild all option sets (hour labels follow 12/24h, day count the month;
  // the static ones are cheap) and select the current values. Programmatic
  // selection fires no VALUE_CHANGED, so nothing loops back into the clock.
  set_hour_dd_options(settings_);
  set_static_time_dd_options(settings_);
  set_day_dd_options(settings_,
                     days_in_month(settings_.set_year, settings_.set_month));
  lv_dropdown_set_selected(settings_.hour_dd, settings_.set_hour);
  lv_dropdown_set_selected(settings_.minute_dd, settings_.set_minute);
  lv_dropdown_set_selected(settings_.month_dd, settings_.set_month - 1);
  lv_dropdown_set_selected(settings_.day_dd, settings_.set_day - 1);
  lv_dropdown_set_selected(settings_.year_dd,
                           settings_.set_year - core::kClockBaseYear);
}

void App::on_settings_page_shown() {
  // Re-seed the Hour/Minute steppers from the live clock whenever the Time & date
  // page is opened, so they reflect the current time instead of the boot-time seed.
  // The pickers vs "set automatically" swap is decided here too: it can only
  // change between visits, and deciding it on entry never moves a row out from
  // under a finger.
  if (settings_.menu != nullptr &&
      lv_menu_get_cur_main_page(settings_.menu) == settings_.device_time_page) {
    seed_time_controls();
    sync_time_rows();
  }
  update_about_view();  // fill About the moment it opens
}

void App::sync_time_rows() {
  if (settings_.time_row == nullptr || settings_.time_auto_note == nullptr) return;
  // Automatic = Auto time is on AND it has actually set the clock this session.
  // Until then (no WiFi, no internet) the pickers are the only way to a real
  // date, so they stay.
  const bool automatic = network_ != nullptr && network_->ntp_enabled() &&
                         network_->ntp_seconds_since_sync() >= 0;
  auto show = [](lv_obj_t* o, bool on) {
    if (o == nullptr || on != lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
    if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
  };
  show(settings_.time_row, !automatic);
  show(settings_.date_row, !automatic);
  show(settings_.time_auto_note, automatic);
}

void App::hour_select(int idx) {
  settings_.set_hour = idx;  // option index == hour in both clock formats
  if (clock_ != nullptr) clock_->set(settings_.set_hour, settings_.set_minute);
}

void App::minute_select(int idx) {
  settings_.set_minute = idx;
  if (clock_ != nullptr) clock_->set(settings_.set_hour, settings_.set_minute);
}

// Any date selection writes the full date (like the time dropdowns). Day
// re-clamps — and its option list resizes — whenever a month/year change
// shortens the month.
void App::apply_date_selection() {
  const int dim = days_in_month(settings_.set_year, settings_.set_month);
  if (settings_.set_day > dim) settings_.set_day = dim;
  set_day_dd_options(settings_, dim);
  if (settings_.day_dd != nullptr)
    lv_dropdown_set_selected(settings_.day_dd, settings_.set_day - 1);
  if (clock_ != nullptr)
    clock_->set_date(settings_.set_year, settings_.set_month, settings_.set_day);
}

void App::month_select(int idx) {
  settings_.set_month = idx + 1;
  apply_date_selection();
}

void App::day_select(int idx) {
  settings_.set_day = idx + 1;
  apply_date_selection();
}

void App::year_select(int idx) {
  settings_.set_year = core::kClockBaseYear + idx;
  apply_date_selection();
}

void App::set_clock_24h(bool on) {
  settings_.clock_24h = on;
  if (clock_ != nullptr) clock_->set_24h(on);
  set_hour_dd_options(settings_);  // relabel the hour options; index == hour
  if (settings_.hour_dd != nullptr)
    lv_dropdown_set_selected(settings_.hour_dd, settings_.set_hour);
}

void App::set_use_fahrenheit(bool on) {
  if (display_ != nullptr) display_->set_use_fahrenheit(on);  // persist
  // Repaint temps now (Home, Settings, Stats) instead of waiting for the next tick.
  if (machine_ != nullptr) {
    const core::MachineSnapshot snap = machine_->snapshot();
    update_temp_panels(snap);
    update_home(home_, snap, battery_state_, clock_->now(), clock_->use_24h(), on,
                scale_->snapshot(), scale_->features(), scale_connect_enabled(),
                brew_->snapshot(), net_status(), heating_);
    update_stats_view();
  }
}

void App::set_drop_negative_flow(bool on) {
  if (display_ != nullptr) display_->set_drop_negative_flow(on);  // persist
  ui::set_flow_drop_negative(home_, on);  // apply + clear the g/s ring
}

void App::set_scope_graph(bool on) {
  if (display_ != nullptr) display_->set_scope_graph(on);  // persist
  ui::set_flow_scope_mode(home_, on);  // apply + reset the plot to the new style
}

void App::set_click_sound(bool on) {
  click_sound_on_ = on;
  if (display_ != nullptr) display_->set_click_sound(on);  // persist
}

// The event-sound switches. Turning one on plays a sound from its group, so
// the level (the chime volume) is judged by ear as you choose.
void App::set_shot_sounds(bool on) {
  shot_sounds_on_ = on;
  if (display_ != nullptr) display_->set_shot_sounds(on);
  if (on) play_cue(core::Cue::ShotDone);
}

void App::set_grinder_link(bool on) {
  grinder_on_ = on;
  if (display_ != nullptr) display_->set_grinder_link(on);
  if (!on && grinder_notice_ != nullptr) close_modal();
  grinder_heard_ = false;  // Status starts again from "Waiting"
}

void App::set_grinder_target(bool on) {
  grinder_target_on_ = on;
  if (display_ != nullptr) display_->set_grinder_target(on);
  if (!on) grinder_pending_target_ = 0;
}

void App::set_milk_sounds(bool on) {
  milk_sounds_on_ = on;
  if (display_ != nullptr) display_->set_milk_sounds(on);
  if (on) play_cue(core::Cue::MilkOnTarget);
}

void App::set_alert_sounds(bool on) {
  alert_sounds_on_ = on;
  if (display_ != nullptr) display_->set_alert_sounds(on);
  if (on) play_cue(core::Cue::SteamReady);
}

void App::play_cue(core::Cue cue, int scale_pct) {
  if (sound_ == nullptr || !sound_->available()) return;
  switch (core::cue_group(cue)) {
    case core::CueGroup::kShot:  if (!shot_sounds_on_) return; break;
    case core::CueGroup::kMilk:  if (!milk_sounds_on_) return; break;
    case core::CueGroup::kAlert: if (!alert_sounds_on_) return; break;
    case core::CueGroup::kNone:  break;
  }
  const int vol = ready_chime_vol_ * scale_pct / 100;
  if (vol > 0) sound_->play(cue, vol);
}

// Link edges, heard: the scale coming and going, and the machine's link
// dropping. The first look only learns the state (a boot is not an event).
// --- phone page (core::RemoteBridge) ---------------------------------------
// The web server (its own task on the P4) never calls into App; it reads the
// snapshot published here and posts commands that refresh() applies through
// the same paths as the touch controls. Nothing here can start the group: the
// command set has no shot, flush or backflush.

void App::sync_switch(lv_obj_t* sw, bool on) {
  if (sw == nullptr || on == lv_obj_has_state(sw, LV_STATE_CHECKED)) return;
  // Programmatic: fires no VALUE_CHANGED, so no loop back into the setter.
  if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
  else lv_obj_remove_state(sw, LV_STATE_CHECKED);
}

void App::new_web_pin() {
  if (network_ == nullptr) return;
  network_->new_web_pin();
  update_settings_view();
}

void App::remote_poll() {
  if (remote_ == nullptr) return;
  core::RemoteCmd c;
  for (int i = 0; i < core::RemoteBridge::kQueueDepth && remote_->take(&c); ++i)
    remote_apply(c);
  remote_publish();
}

void App::remote_feed(const core::BrewSnapshot& b, const core::ScaleSnapshot& s) {
  if (remote_ == nullptr) return;
  const bool collecting =
      b.phase == core::ShotPhase::kBrewing || b.phase == core::ShotPhase::kSettling;
  if (collecting && !remote_in_shot_) remote_->shot_begin();
  remote_in_shot_ = collecting;
  // Same gates as the Home plot: nothing before the baseline is confirmed
  // (the tare window's readings are garbage), shot grams for unwired shots.
  if (!collecting || !s.connected) return;
  if (b.phase == core::ShotPhase::kBrewing && !b.baseline_set) return;
  const float g = s.weight_g - (core::unwired_net_weight(b) ? b.start_weight_g : 0.0f);
  remote_->shot_sample(b.shot_ms, g);
  remote_last_g_ = g;
}

void App::remote_publish() {
  core::RemoteLive l;
  if (machine_ != nullptr) {
    const core::MachineSnapshot m = machine_->snapshot();
    l.link = m.link;
    l.on = m.power == core::Power::On;
    l.brewing = m.brewing;
    l.brew_c = m.brew_temp_c;
    l.steam_c = m.boiler_temp_c;
    // While an edit is in flight show the value being sent (as the screen
    // does), so the phone doesn't flick back during the round trip.
    l.brew_set = settings_.brew_dirty ? settings_.brew_target : m.brew_target_c;
    l.steam_on = settings_.steam_enable_dirty ? settings_.steam_enabled : m.steam_enabled;
    l.steam_level = settings_.boiler_level;
    l.steam_set = settings_.boiler_dirty ? core::kSteamLevelsC[settings_.boiler_level]
                                         : m.boiler_target_c;
  }
  l.heating = heating_;
  if (scale_ != nullptr) {
    const core::ScaleSnapshot sc = scale_->snapshot();
    l.scale_connected = sc.connected;
    l.weight_g = sc.weight_g;
    l.scale_batt = sc.connected && sc.battery_valid ? sc.battery_pct : -1;
  }
  l.scale_paired = scale_provisioner_ != nullptr && !scale_provisioner_->saved_name().empty();
  if (brew_ != nullptr) {
    const core::BrewSnapshot b = brew_->snapshot();
    l.phase = b.phase;
    l.mode = b.mode;
    l.shot_ms = b.shot_ms;
    l.target_g = b.target_weight_g;
    l.shot_g = b.phase == core::ShotPhase::kIdle ? 0.0f : remote_last_g_;
  }
  if (updates_ != nullptr) {
    const core::UpdateInfo u = updates_->info();
    l.update_available = u.available;
    l.update_checking = updates_->checking();
    l.update_check_ok = updates_->last_check_ok();
    l.update_check_seq = updates_->check_seq();
    std::snprintf(l.update_version, sizeof(l.update_version), "%s", u.version.c_str());
    if (u.version != remote_notes_version_) {  // the notes only change with it
      remote_notes_version_ = u.version;
      remote_->set_update_notes(u.notes);
    }
  }
  // The grinder link: Tondo as the E64 WS's Xenia (core/grinder.h).
  {
    core::GrinderInput gi;
    gi.machine_on = l.link == core::Link::Connected && l.on;
    gi.brew_c = l.brew_c;
    gi.brew_set = l.brew_set;
    gi.phase = l.phase;
    gi.shot_ms = l.shot_ms;
    gi.shot_g = l.shot_g;
    grinder_.update(lv_tick_get(), gi);
    l.grinder_enabled = grinder_on_;
    l.grinder = grinder_.mako();
  }
  l.can_dim = display_ != nullptr && display_->supports_brightness();
  l.has_sound = sound_ != nullptr && sound_->available();
  using RS = core::RemoteSetting;
  auto set = [&l](RS k, float v) { l.settings[static_cast<int>(k)] = v; };
  set(RS::kBrightness, static_cast<float>(settings_.brightness));
  set(RS::kScreenTimeout, static_cast<float>(settings_.screen_timeout_min));
  set(RS::kIdleScreen, static_cast<float>(settings_.screensaver_style));
  set(RS::kFahrenheit, display_ != nullptr && display_->use_fahrenheit() ? 1.0f : 0.0f);
  set(RS::kClock24h, clock_ != nullptr && clock_->use_24h() ? 1.0f : 0.0f);
  set(RS::kClickSound, click_sound_on_ ? 1.0f : 0.0f);
  set(RS::kShotSounds, shot_sounds_on_ ? 1.0f : 0.0f);
  set(RS::kMilkSounds, milk_sounds_on_ ? 1.0f : 0.0f);
  set(RS::kAlertSounds, alert_sounds_on_ ? 1.0f : 0.0f);
  set(RS::kChimeVolume, static_cast<float>(ready_chime_vol_));
  set(RS::kChimeMelody, static_cast<float>(ready_chime_mel_));
  set(RS::kTargetG, settings_.target_g);
  if (brew_ != nullptr) {
    const core::BrewSnapshot b = brew_->snapshot();
    set(RS::kAutoFlush, static_cast<float>(b.flush_s));
    set(RS::kFlushDelay, static_cast<float>(b.flush_delay_s));
  }
  set(RS::kReviewHold, static_cast<float>(settings_.review_hold_s));
  if (updates_ != nullptr) {
    set(RS::kUpdateCadence, static_cast<float>(updates_->check_cadence()));
    set(RS::kBetaUpdates, updates_->beta_channel() ? 1.0f : 0.0f);
  }
  remote_->publish(l);
}

void App::remote_apply(const core::RemoteCmd& c) {
  using K = core::RemoteCmdKind;
  const bool connected =
      machine_ != nullptr && machine_->snapshot().link == core::Link::Connected;
  const bool f = display_ != nullptr && display_->use_fahrenheit();
  switch (c.kind) {
    case K::kPower: {
      if (!connected) return;
      const core::Power prev = machine_->snapshot().power;
      const bool want = c.value != 0.0f;
      if (want == (prev == core::Power::On)) return;
      machine_->set_power(want);
      // The Home button's "Working..." state, exactly as a tap sets it.
      home_.power_pending_from = prev;
      home_.power_pending_until = lv_tick_get() + 8000;
      return;
    }
    case K::kBrewTemp: {
      if (!connected) return;
      const float v = std::round(c.value * 10.0f) / 10.0f;
      settings_.brew_target = clampf(v, core::kBrewTargetMinC, core::kBrewTargetMaxC);
      settings_.brew_dirty = true;
      set_brew_label(settings_, true, f);
      set_temp_controls_enabled(settings_, true);
      sync_home_setpoints(true);
      machine_->set_brew_target(settings_.brew_target);
      return;
    }
    case K::kSteamEnabled:
      if (connected) steam_set_enabled(c.value != 0.0f);
      return;
    case K::kSteamLevel: {
      if (!connected) return;
      const int lvl = static_cast<int>(std::lround(c.value));
      boiler_adjust(lvl - settings_.boiler_level);  // clamps to 0..2
      return;
    }
    case K::kSetting:
      remote_apply_setting(c.setting, c.value);
      update_settings_view();
      return;
    case K::kCheckUpdate:
      if (updates_ != nullptr && network_ != nullptr &&
          network_->status() == core::NetState::Connected)
        updates_->request_check();  // a found update gets the usual notice
      return;
    case K::kInstall:
      if (updates_ != nullptr && updates_->info().available) request_install();
      return;
    case K::kReboot: {
      // The phone has already written the restored settings into NVS.
      lv_obj_t* card = open_modal("Settings restored",
                                  "Settings came in from the phone. Tondo is restarting.");
      (void)card;
      if (reboot_timer_ == nullptr) {
        reboot_timer_ = lv_timer_create(on_restore_hold_done, 1500, this);
        lv_timer_set_repeat_count(reboot_timer_, 1);
      }
      return;
    }
    case K::kGrinderRatio: {
      if (!grinder_on_) return;
      const int w = static_cast<int>(std::lround(c.value));
      grinder_weight_ = w;
      grinder_.set_ratio(w, c.aux);
      const float t = core::grinder_target_g(w);
      if (!grinder_target_on_ || t <= 0) return;
      // Never move the target under a running shot (its auto-stop reads it):
      // a dose ground for the next cup waits for this one to finish.
      if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) {
        grinder_pending_target_ = t;
        return;
      }
      grinder_pending_target_ = 0;
      if (t != settings_.target_g) {
        settings_.target_g = t;
        target_adjust(0);  // labels + the controller, as a tap would
      }
      return;
    }
    case K::kGrinderReady:
      if (grinder_on_) open_grinder_notice();
      return;
  }
}

void App::remote_apply_setting(core::RemoteSetting s, float value) {
  using RS = core::RemoteSetting;
  const int v = static_cast<int>(std::lround(value));
  const bool on = value != 0.0f;
  switch (s) {
    case RS::kBrightness: {
      if (display_ == nullptr || !display_->supports_brightness()) return;
      int b = (v + 5) / 10 * 10;
      b = b < 10 ? 10 : (b > 100 ? 100 : b);
      settings_.brightness = b;
      set_brightness_label(settings_);
      display_->set_brightness(b);
      return;
    }
    case RS::kScreenTimeout: {
      if (display_ == nullptr) return;
      bool known = false;
      for (int m : kDimMinutes) known = known || m == v;
      if (!known) return;
      settings_.screen_timeout_min = v;
      display_->set_screen_timeout_min(v);
      set_dim_label(settings_);
      sync_saver_row(settings_);
      return;
    }
    case RS::kIdleScreen: {
      if (display_ == nullptr || v < 0 || v >= kSaverCount) return;
      if (v == core::IDisplaySettings::kSaverClock && !ui::is_round(screen_)) return;
      settings_.screensaver_style = v;
      display_->set_screensaver_style(v);
      sync_saver_row(settings_);
      return;
    }
    case RS::kFahrenheit:
      sync_switch(settings_.units_switch, on);
      set_use_fahrenheit(on);
      return;
    case RS::kClock24h:
      sync_switch(settings_.clock_mode_switch, on);
      set_clock_24h(on);
      return;
    case RS::kClickSound:
      sync_switch(settings_.click_sound_switch, on);
      set_click_sound(on);
      return;
    case RS::kShotSounds:
      sync_switch(settings_.shot_sounds_switch, on);
      set_shot_sounds(on);
      return;
    case RS::kMilkSounds:
      sync_switch(settings_.milk_sounds_switch, on);
      set_milk_sounds(on);
      return;
    case RS::kAlertSounds:
      sync_switch(settings_.alert_sounds_switch, on);
      set_alert_sounds(on);
      return;
    case RS::kChimeVolume:
      set_ready_chime_vol(v, /*audition=*/false);
      return;
    case RS::kChimeMelody: {
      if (!(v == core::kReadyMelodyRandom || (v >= 0 && v <= core::ready_melody_count())))
        return;
      ready_chime_mel_ = v;
      if (display_ != nullptr) display_->set_ready_chime_melody(v);
      set_chime_mel_label(settings_, v);
      return;
    }
    case RS::kTargetG:
      settings_.target_g = clampf(std::round(value), 5.0f, 120.0f);
      target_adjust(0);  // labels + the controller, as a tap would
      return;
    case RS::kAutoFlush: {
      if (brew_ == nullptr) return;
      bool known = false;
      for (int x : kFlushChoices) known = known || x == v;
      if (!known) return;
      brew_->set_flush_s(v);
      set_flush_label(settings_, v);
      return;
    }
    case RS::kFlushDelay: {
      if (brew_ == nullptr) return;
      bool known = false;
      for (int x : kFlushDelayChoices) known = known || x == v;
      if (!known) return;
      brew_->set_flush_delay_s(v);
      set_flush_delay_label(settings_, v);
      return;
    }
    case RS::kReviewHold:
      settings_.review_hold_s = (v + 2) / 5 * 5;
      review_hold_adjust(0);  // clamps to 5..120, labels, the controller
      return;
    case RS::kUpdateCadence: {
      if (updates_ == nullptr || v < 0 || v > 3) return;
      updates_->set_check_cadence(v);
      static const char* kCadence[] = {"Off", "On boot", "Daily", "Hourly"};
      if (settings_.update_check_value != nullptr)
        lv_label_set_text(settings_.update_check_value, kCadence[v]);
      sync_beta_row();
      return;
    }
    case RS::kBetaUpdates:
      sync_switch(settings_.beta_switch, on);
      set_beta_updates(on);
      return;
    case RS::kCount:
      return;
  }
}

void App::link_sounds_poll() {
  if (scale_ != nullptr) {
    const bool up = scale_->snapshot().connected;
    if (scale_link_known_ && up != scale_link_was_)
      play_cue(up ? core::Cue::ScaleConnected : core::Cue::ScaleDisconnected);
    // A scale arriving means someone is at the machine: wake the screen (the
    // device keeps looking for the scale under the idle screen, so switching
    // the scale on is a way to wake Tondo). Same wake as the ready alert —
    // reset the inactivity clock, then let the idle poll take the saver down
    // now rather than on its next tick. Only the edge: the first look at
    // boot just learns the state.
    if (scale_link_known_ && up && !scale_link_was_) {
      lv_display_trigger_activity(nullptr);
      screensaver_tick();
    }
    scale_link_was_ = up;
    scale_link_known_ = true;
  }
  if (machine_ != nullptr) {
    const bool up = machine_->snapshot().link == core::Link::Connected;
    if (machine_link_known_ && machine_link_was_ && !up) play_cue(core::Cue::MachineLost);
    machine_link_was_ = up;
    machine_link_known_ = true;
  }
}

void App::cycle_ready_melody() {
  const int count = core::ready_melody_count();
  // Off -> each melody -> Random -> Off.
  int next;
  if (ready_chime_mel_ == core::kReadyMelodyRandom) next = 0;
  else if (ready_chime_mel_ >= count) next = core::kReadyMelodyRandom;
  else next = ready_chime_mel_ + 1;
  ready_chime_mel_ = next;
  if (display_ != nullptr) display_->set_ready_chime_melody(next);  // persist
  set_chime_mel_label(settings_, next);
  // Audition the WHOLE tune — one note says nothing about a melody. The
  // priority rides one above the real chime's so each tap INTERRUPTS the
  // previous audition (equal priority would be dropped, and a long melody
  // would swallow every tap made while it rings). A muted volume setting
  // still auditions at 50% so the choice is audible; the real chime stays
  // governed by both settings.
  if (next > 0 && sound_ != nullptr) {
    core::Playback p = core::ready_melody_playback(
        melody_variant(next), ready_chime_vol_ > 0 ? ready_chime_vol_ : 50);
    ++p.priority;
    sound_->play(p);
  }
}

// Chime volume. The scale here is a plain linear 0-100 (0 = Off); the audio
// layer maps it onto a dB curve so equal steps sound like equal steps (see
// kChimeRangeDb in sound.cpp). `audition` is false while a slider drag is in
// flight — dragging would otherwise fire a note per pixel.
void App::set_ready_chime_vol(int percent, bool audition) {
  const int v = percent < 0 ? 0 : percent > 100 ? 100 : percent;
  const bool changed = v != ready_chime_vol_;
  ready_chime_vol_ = v;
  set_chime_vol_label(settings_, v);
  if (settings_.chime_vol_slider != nullptr &&
      lv_slider_get_value(settings_.chime_vol_slider) != v) {
    lv_slider_set_value(settings_.chime_vol_slider, v, LV_ANIM_OFF);
  }
  if (!changed && !audition) return;
  if (display_ != nullptr) display_->set_ready_chime_volume(v);  // persist
  // Audition the level you just landed on — one note, so nudging stays quick.
  // Play the SELECTED melody's note (Blue's when the melody is Off, so the
  // level is still audible while choosing). Priority bumped like the melody
  // audition so it cuts through a still-ringing melody preview.
  if (audition && v > 0 && sound_ != nullptr) {
    core::Playback p = core::ready_melody_sample(
        ready_chime_mel_ > 0 ? melody_variant(ready_chime_mel_) : 0, v);
    ++p.priority;
    sound_->play(p);
  }
}

void App::ready_chime_vol_adjust(int dir) {
  set_ready_chime_vol(ready_chime_vol_ + dir * kChimeVolStep, /*audition=*/true);
}

void App::set_perf_overlay(bool on) {
  if (display_ != nullptr) display_->set_perf_overlay(on);  // persist
  apply_perf_overlay(on, ui::is_round(screen_));  // show/hide the LVGL sysmon label now
}

void App::toggle_perf_overlay() {
  if (display_ == nullptr) return;
  const bool on = !display_->perf_overlay();
  set_perf_overlay(on);
  show_toast(on ? "Performance overlay on" : "Performance overlay off");
}

void App::theme_select(int idx) {
  const int n = ui::theme::count();
  if (idx < 0) idx = settings_.theme_index + 1;  // tap cycles to the next scheme
  settings_.theme_index = (idx % n + n) % n;
  set_theme_label(settings_);  // instant name feedback before the recolor
  // Defer the recolor: rebuilding the screen here would delete the button that's
  // mid-click. lv_async_call runs it after this handler returns.
  if (!theme_rebuild_pending_) {
    theme_rebuild_pending_ = true;
    lv_async_call(theme_rebuild_cb, this);
  }
}

void App::apply_pending_theme() {
  theme_rebuild_pending_ = false;
  if (display_ != nullptr) display_->set_theme(settings_.theme_index);  // persist
  rebuild();
}

void App::apply_layout_rebuild() {
  layout_rebuild_pending_ = false;
  rebuild();
}

void App::request_layout_rebuild(int section) {
  rebuild_section_ = section;
  if (!layout_rebuild_pending_) {
    layout_rebuild_pending_ = true;
    lv_async_call(layout_rebuild_cb, this);  // safe to rebuild after this handler
  }
}

void App::rebuild() {
  if (machine_ == nullptr) return;  // never built yet
  const int section = rebuild_section_;
  rebuild_section_ = kSectionDeviceDisplay;  // default (the theme button's page)
  // Preserve the section page's scroll position so a rebuild (theme cycling)
  // doesn't bounce the user back to the top each tap.
  int32_t scroll_y = 0;
  if (lv_obj_t* old_page = settings_section_page(settings_, section))
    scroll_y = lv_obj_get_scroll_y(old_page);

  // Pass updates_ back in. build()'s `updates` parameter is defaulted, and
  // omitting it here set updates_ = nullptr on EVERY layout rebuild -- which
  // hid the About page's "Check for updates" row AND the Settings cadence
  // row, and made manual checks silently no-op, for the rest of the session.
  // Rebuilds fire on theme changes and on scale connect/disconnect, so it
  // looked sporadic. (Automatic checks were unaffected: main.cpp drives those
  // through g_update_check directly, not through the App.)
  build(*machine_, *provisioner_, *battery_, *display_, *clock_, *history_, *scale_,
        *scale_provisioner_, *brew_, *network_, *sound_, *shots_, screen_, updates_,
        backup_);
  show_tab(1);                       // back to Settings...
  select_settings_section(section);  // ...on the section that triggered the rebuild

  if (lv_obj_t* new_page = settings_section_page(settings_, section)) {
    lv_obj_update_layout(new_page);  // compute the scroll range first
    lv_obj_scroll_to_y(new_page, scroll_y, LV_ANIM_OFF);
  }
}

void App::commit_temp_edits() {
  // Edits are written on each press now; this is just a safety re-assert of the
  // latest value when leaving a screen. We do NOT clear dirty here — that happens
  // on machine confirmation (update_temp_panels), so the value can't revert.
  if (machine_ == nullptr) return;
  if (settings_.brew_dirty) machine_->set_brew_target(settings_.brew_target);
  if (settings_.boiler_dirty)
    machine_->set_steam_target(core::kSteamLevelsC[settings_.boiler_level]);
}

void App::update_temp_panels(const core::MachineSnapshot& s) {
  const bool connected = s.link == core::Link::Connected;
  if (connected) {
    // Track the machine's polled values whenever we're not mid-edit, so an
    // app-side change flows in as the new value/starting point (and the early-
    // connect race where the first read hasn't populated temps self-corrects).
    if (!settings_.steam_enable_dirty) {
      settings_.steam_enabled = s.steam_enabled;
    } else if (s.steam_enabled == settings_.steam_enabled) {
      settings_.steam_enable_dirty = false;  // machine confirmed the toggle
    }
    if (settings_.steam_switch == nullptr) {
      // round glass: no switch; the Steam row's value reads "Off" instead
    } else if (settings_.steam_enabled) {
      lv_obj_add_state(settings_.steam_switch, LV_STATE_CHECKED);
    } else {
      lv_obj_remove_state(settings_.steam_switch, LV_STATE_CHECKED);
    }

    // Track the machine's value unless we have an unconfirmed local edit; clear
    // the edit once the machine reports it back (then resume tracking).
    if (!settings_.brew_dirty) {
      settings_.brew_target = s.brew_target_c;
    } else if (std::fabs(s.brew_target_c - settings_.brew_target) < 0.05f) {
      settings_.brew_dirty = false;
    }
    set_brew_label(settings_, true, display_->use_fahrenheit());

    if (!settings_.boiler_dirty) {
      settings_.boiler_level = nearest_steam_level(s.boiler_target_c);
    } else if (nearest_steam_level(s.boiler_target_c) == settings_.boiler_level) {
      settings_.boiler_dirty = false;
    }
    set_boiler_label(settings_, true, display_->use_fahrenheit());  // reflects level + steam on/off
    set_temp_controls_enabled(settings_, true);
    sync_home_setpoints(true);
  } else {
    settings_.brew_dirty = false;
    settings_.boiler_dirty = false;
    settings_.steam_enable_dirty = false;
    set_brew_label(settings_, false, display_->use_fahrenheit());
    set_boiler_label(settings_, false, display_->use_fahrenheit());
    set_temp_controls_enabled(settings_, false);
    sync_home_setpoints(false);
  }
}

void App::show_tab(int index) {
  if (tabview_ != nullptr) lv_tabview_set_active(tabview_, index, LV_ANIM_OFF);
  sync_round_backdrop();
}

void App::sync_round_backdrop() {
  // The round-glass backdrop (black + bezel arcs) lives behind the whole
  // tabview and shows through every tab. The arcs are Home's: off Home they
  // hide.
  if (home_.rg_ring == nullptr || tabview_ == nullptr) return;
  const bool on_home = lv_tabview_get_tab_active(tabview_) == 0;
  if (on_home == lv_obj_has_flag(home_.rg_ring, LV_OBJ_FLAG_HIDDEN)) {
    if (on_home) lv_obj_remove_flag(home_.rg_ring, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(home_.rg_ring, LV_OBJ_FLAG_HIDDEN);
  }
}

void App::toggle_power() {
  if (machine_ == nullptr) return;
  const core::Link link = machine_->snapshot().link;
  // Setup incomplete -> the Power button reads "Set up" (see home_tab.cpp) and
  // is the shortcut into finishing it, rather than a dead greyed-out "Connect".
  // Both states land in the same place: Unconfigured has no machine chosen yet,
  // NeedsToken has one but never completed pairing.
  if (link == core::Link::Unconfigured || link == core::Link::NeedsToken) {
    show_tab(1);  // Settings
    select_settings_section(kSectionMicraBt);
    return;
  }
  if (link == core::Link::Connected) {
    const core::Power prev = machine_->snapshot().power;
    machine_->set_power(prev != core::Power::On);
    // Immediate feedback for the 1-3 s command->report lag: the button
    // disables and reads "Working..." until the reported power changes (see
    // HomeWidgets::power_pending_until). 8 s deadline = a couple of poll
    // rounds past the normal confirm, so a swallowed command can't lock it.
    home_.power_pending_from = prev;
    home_.power_pending_until = lv_tick_get() + 8000;
    refresh();
    return;
  }
  // Repurposed "Offline" button: when configured but disconnected, a tap starts the
  // BLE connection (mirrors the Settings Connect button). Other states show the
  // button disabled, so this is a defensive no-op for them.
  if (link == core::Link::Disconnected && provisioner_ != nullptr) {
    provisioner_->set_connect_enabled(true);
    refresh();  // reflect Connecting on Home + the Settings Connect/Disconnect button
  }
}

void App::tare_scale() {
  // Refused mid-shot: covers the tap that lands between a shot starting and
  // the next refresh visibly disabling the button.
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) return;
  if (scale_ != nullptr) scale_->tare();
}

void App::cycle_scale_device_setting(int index) {
  if (scale_ == nullptr || !scale_->snapshot().connected) return;
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) return;
  if (index < 0 || index >= scale_->device_setting_count()) return;
  const core::ScaleSettingDesc d = scale_->device_setting(index);
  if (d.option_count <= 0 || d.read_only) return;
  const int cur = scale_->device_setting_value(index);
  // Cycle only through the WRITABLE options (some values display but can't
  // be set over BLE — writable_count). -1 ("--": not read back yet, or a
  // value we don't offer) starts at the first option rather than guessing.
  const int writable = (d.writable_count > 0 && d.writable_count < d.option_count)
                           ? d.writable_count
                           : d.option_count;
  const int next = (cur < 0 || cur + 1 >= writable) ? 0 : cur + 1;
  scale_->set_device_setting(index, next);
  update_scale_view();  // show the optimistic value now, not next refresh
}

void App::cycle_flush() {
  if (brew_ == nullptr) return;
  const int cur = brew_->snapshot().flush_s;
  int i = 0;
  while (i < kFlushCount && kFlushChoices[i] != cur) ++i;
  const int next = kFlushChoices[(i + 1) % kFlushCount];  // unknown value -> wraps to Off
  brew_->set_flush_s(next);
  set_flush_label(settings_, next);  // also shows/hides the delay row
}

void App::cycle_flush_delay() {
  if (brew_ == nullptr) return;
  const int cur = brew_->snapshot().flush_delay_s;
  int i = 0;
  while (i < kFlushDelayCount && kFlushDelayChoices[i] != cur) ++i;
  const int next = kFlushDelayChoices[(i + 1) % kFlushDelayCount];
  brew_->set_flush_delay_s(next);
  set_flush_delay_label(settings_, next);
}

void App::cycle_flow_smooth() {
  if (display_ == nullptr) return;
  int level = display_->flow_smooth();
  level = (level + 1) % 4;
  display_->set_flow_smooth(level);
  if (settings_.smooth_value != nullptr)
    lv_label_set_text(settings_.smooth_value, kSmoothName[level]);
  ui::set_shot_smoothing(home_, level);
}

void App::cycle_shot_window_growth() {
  if (display_ == nullptr) return;
  int mode = display_->shot_window_growth();
  mode = (mode + 1) % 3;
  display_->set_shot_window_growth(mode);
  if (settings_.xgrow_value != nullptr)
    lv_label_set_text(settings_.xgrow_value, kWindowGrowthName[mode]);
  ui::set_shot_window_growth(home_, mode);
}

void App::cycle_screen_timeout() {
  if (display_ == nullptr) return;
  int i = 0;
  while (i < kDimCount && kDimMinutes[i] != settings_.screen_timeout_min) ++i;
  const int mins = kDimMinutes[(i + 1) % kDimCount];  // unknown value -> wraps to Off
  settings_.screen_timeout_min = mins;
  display_->set_screen_timeout_min(mins);
  set_dim_label(settings_);
  sync_saver_row(settings_);  // the style row hides while the timeout is Off
}

void App::cycle_screensaver_style() {
  if (display_ == nullptr) return;
  settings_.screensaver_style = (settings_.screensaver_style + 1) % kSaverCount;
  // Clock is designed for the circle; rectangular screens skip it.
  if (settings_.screensaver_style == core::IDisplaySettings::kSaverClock &&
      !ui::is_round(screen_))
    settings_.screensaver_style = core::IDisplaySettings::kSaverLion;
  display_->set_screensaver_style(settings_.screensaver_style);
  sync_saver_row(settings_);
}

void App::screensaver_tick() {
  if (display_ == nullptr) return;
  // A shot is NOT idle. LVGL's inactivity clock only resets on input, so a
  // brew that nobody touches counts as idle and the saver blanks the live shot
  // graph -- the one moment the screen matters most. Harmless at the old 5-min
  // minimum; routine at 1 min, which is why the gate lands with that option.
  // Keep the clock reset (not just the saver suppressed) so the full timeout
  // starts from the END of the shot rather than firing the instant it stops.
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) {
    lv_display_trigger_activity(nullptr);
  }
  // Nor is a setup portal: while the token or WiFi instructions modal is up
  // the user is on their phone reading the screen's QR/SSID, not touching
  // the glass, and the saver would blank exactly what they need. (The AP
  // itself has its own 5 min auto-close in TokenSetup.)
  if (wifi_setup_shown_ || wifi_portal_shown_) {
    lv_display_trigger_activity(nullptr);
  }
  // Nor is the ready alert: it exists to be seen from across the room, so it
  // holds the idle screen off until it's dismissed or gives up.
  if (ready_alert_ != nullptr) {
    lv_display_trigger_activity(nullptr);
  }
  // Nor is the Milk sheet: nobody touches the glass while pouring. It closes
  // itself once left alone (milk_poll), and the timeout runs from there.
  if (milk_arc_ != nullptr) {
    lv_display_trigger_activity(nullptr);
  }
  // Nor is the grinder notice: the owner is at the machine with a full basket.
  if (grinder_notice_ != nullptr) {
    lv_display_trigger_activity(nullptr);
  }
  const int mins = settings_.screen_timeout_min;
  const bool idle = mins > 0 && lv_display_get_inactive_time(nullptr) >=
                                    static_cast<uint32_t>(mins) * 60000u;
  if (idle == screensaver_on_) return;  // touch resets LVGL's inactivity clock
  screensaver_on_ = idle;
  if (idle) {
    // Lion, Dim and Clock all keep the backlight at the per-board dim floor;
    // only Off drops it to zero. What covers the screen is start_screensaver's
    // business (black + lion, nothing, black, or the clock).
    const int style = settings_.screensaver_style;
    const bool lights_out = style == core::IDisplaySettings::kSaverOff;
    display_->set_screensaver(lights_out
                                  ? core::IDisplaySettings::SaverMode::kBlank
                                  : core::IDisplaySettings::SaverMode::kDim);
    start_screensaver(style);
  } else {
    display_->set_screensaver(core::IDisplaySettings::SaverMode::kOff);
    stop_screensaver();
    // Surface an update notice that arrived while the screen was asleep, now
    // that the user has woken it — this is the natural moment to see it.
    if (update_notice_pending_) {
      update_notice_pending_ = false;
      open_update_modal();
    }
  }
}

void App::start_screensaver(int style) {
  stop_screensaver();
  close_dial();  // on the top layer, it would float over the saver
  if (style == core::IDisplaySettings::kSaverClock && ui::is_round(screen_)) {
    start_clock_saver();
    return;
  }
  // A full-screen cover on the top layer. Its first job in every style is to
  // swallow the waking tap so it can't press whatever control happens to sit
  // under the finger. Off paints it opaque black; Dim leaves
  // it fully transparent so the live UI stays readable at the dimmed
  // backlight -- that IS the screensaver as it was before the lion, and a
  // black screen with the backlight still burning would buy nothing over Off.
  const bool dim_only = style == core::IDisplaySettings::kSaverDim;
  const bool blank = style == core::IDisplaySettings::kSaverOff;
  if (blank || dim_only) {
    // Nothing to draw: lights out, or the UI shows through.
    saver_layer_ = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(saver_layer_);
    lv_obj_set_size(saver_layer_, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(saver_layer_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(saver_layer_, dim_only ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    lv_obj_add_flag(saver_layer_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(saver_layer_, LV_OBJ_FLAG_SCROLLABLE);
    return;
  }
  // The lion gets its OWN SCREEN, loaded in place of the UI, rather than
  // a cover on the top layer. LVGL composites the active screen inside every
  // dirty rectangle before painting the top layer over it, so a top-layer
  // saver paid for the Home widgets beneath the drawing's box on every frame
  // -- and that, not the image blit, was the frame cost (4.3C, 2026-09-17:
  // the 60% Apollo artwork, since removed, ran 13 fps / 60 ms whether
  // blended per frame or blitted pre-baked). Invalidations on an inactive
  // screen are dropped by LVGL, so
  // the UI costs nothing while it is unloaded, and wake is one full redraw
  // -- the same as a tab switch.
  // DEAD END, do not retry: hiding the UI screen with LV_OBJ_FLAG_HIDDEN
  // under a top-layer cover instead (b828884). It BREAKS THE ERASE PATH: the
  // area behind each old position is never repainted, so the trail persists
  // and the panel fills with lions; waking was also visibly slow (seconds),
  // for a reason never pinned down. Both HW-observed on the 4.3C. The graph
  // pause in the flow tick (skipped while the saver is up) still matters: the
  // capture ring keeps being fed either way.
  saver_prev_screen_ = lv_screen_active();
  saver_screen_ = lv_obj_create(nullptr);
  lv_obj_remove_style_all(saver_screen_);
  lv_obj_set_style_bg_color(saver_screen_, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(saver_screen_, LV_OPA_COVER, 0);
  lv_obj_add_flag(saver_screen_, LV_OBJ_FLAG_CLICKABLE);  // swallows the waking tap
  lv_obj_remove_flag(saver_screen_, LV_OBJ_FLAG_SCROLLABLE);
  lv_screen_load(saver_screen_);

  saver_img_ = lv_image_create(saver_screen_);
  // LVGL quirk (9.5, lv_image.c LV_EVENT_REFR_EXT_DRAW_SIZE): a scaled image
  // pads its invalidation area by the transformed size of its BOX -- which
  // under STRETCH is already the scaled size, so the padding is box*(scale-1)
  // on every side. Harmless when scaling DOWN (negative, clamped to 0), but
  // scaling UP the single 101x192 asset of v0.12.0-v0.12.2 made the lion
  // dirty 437x574 = 251K px per frame on the 720-tall P4 5"/7" and 561x691 =
  // 388K on the 8" -- six to seven times the lion's own box, and the saver
  // regression on those boards (30 -> 12 fps, 75 -> 93% CPU on the 5"). With
  // STRETCH the drawn pixels ARE the box, so no padding is needed: clamp it
  // to zero. Only the stretched fallback in set_saver_art needs it, but it is
  // a no-op for a 1:1 image (ext draw size is already 0), so it is registered
  // once here, BEFORE any align, so the refresh that STRETCH triggers already
  // sees it; user callbacks run after the widget's own handler, so the zero
  // wins. The sim asserts every screensaver render invalidates only its box
  // (src/sim/main.cpp).
  lv_obj_add_event_cb(
      saver_img_,
      [](lv_event_t* e) { *static_cast<int32_t*>(lv_event_get_param(e)) = 0; },
      LV_EVENT_REFR_EXT_DRAW_SIZE, nullptr);
  saver_color_i_ = 0;
  set_saver_art();
  const ui::Band box = saver_box();
  lv_obj_set_pos(saver_img_, box.x + box.w / 7, box.y + box.h / 5);
  // 1 px per frame on every board: at ~30 fps that is ~30 px/s -- a slow
  // drift, but each frame moves by the smallest possible step, which reads
  // smoother than a faster 2-3 px hop (owner, 4.3C bench, 2026-09-17).
  saver_vx_ = 1;
  saver_vy_ = 1;
  saver_anim_ = lv_timer_create(on_saver_anim_timer, 33, this);
}

void App::set_saver_art() {
  if (saver_img_ == nullptr) return;
  // Size the artwork to its share of the screen height (ui::saver_art_height,
  // 60% on every board). Each img_*.h carries one PRESCALED
  // variant per screen tier (240/480/600/720/800), so every board draws it
  // 1:1 -- no transform at all, which is the cheaper path per pixel (a scaled
  // lv_image costs ~0.77us/px vs ~0.39 for solid fills on the 4.3C) AND
  // sidesteps the LVGL padding quirk noted in start_screensaver. A screen
  // height the generator doesn't list falls back to the nearest variant,
  // stretched.
  const ui::Band box = saver_box();
  const int target_h = ui::saver_art_height(box.h);
  const ui::ArtMap& map = ui::saver_art_map(target_h);
  // A8 map recolored by LVGL per frame. MEASURED and rejected (4.3C bench,
  // 2026-09-17): pre-blending the drawing once per bounce into an opaque
  // RGB565 PSRAM copy (100 KB for the Apollo artwork on the 4.3C, 279 KB on the X-8)
  // saved 2 ms of an ~28 ms frame (18|10 -> 16|9) and no fps -- the blend
  // is not where the time goes. Don't bring it back for speed.
  const lv_image_dsc_t* src = ui::saver_art_a8(map);
  lv_obj_set_style_image_recolor(saver_img_, lv_color_hex(kSaverColors[saver_color_i_]), 0);
  lv_obj_set_style_image_recolor_opa(saver_img_, LV_OPA_COVER, 0);
  lv_image_set_src(saver_img_, src);  // same pointer every time; contents changed
  core::logf("saver: lion %dx%d\n", map.w, map.h);
  const int src_w = static_cast<int>(src->header.w);
  const int src_h = static_cast<int>(src->header.h);
  // Explicit box + STRETCH rather than lv_image_set_scale() for the fallback:
  // a SCALED lv_image keeps its FULL-SIZE layout box, and LVGL invalidates the
  // box, not the drawn pixels (on the 4.3C that dirtied ~135K px/frame to move
  // a lion covering ~12K). An explicit size makes box == drawn size.
  const int dh = src_h > target_h ? src_h - target_h : target_h - src_h;
  const bool native_fits = dh * 10 <= target_h;  // within 10% of the target
  const int h = native_fits ? src_h : target_h;
  const int w = native_fits ? src_w : src_w * target_h / src_h;
  lv_obj_set_size(saver_img_, w, h);
  if (!native_fits) lv_image_set_inner_align(saver_img_, LV_IMAGE_ALIGN_STRETCH);
}

void App::stop_screensaver() {
  if (saver_anim_ != nullptr) {
    lv_timer_delete(saver_anim_);
    saver_anim_ = nullptr;
  }
  if (saver_layer_ != nullptr) {
    lv_obj_delete(saver_layer_);
    saver_layer_ = nullptr;
  }
  if (saver_screen_ != nullptr) {
    if (saver_prev_screen_ != nullptr) lv_screen_load(saver_prev_screen_);
    lv_obj_delete(saver_screen_);
    saver_screen_ = nullptr;
    saver_prev_screen_ = nullptr;
  }
  saver_img_ = nullptr;
  // The clock saver's widgets died with saver_screen_.
  saver_clock_ = saver_day_ = saver_orb_ = saver_orb_temp_ = saver_orb_state_ = nullptr;
}

void App::saver_anim_tick() {
  if (saver_orb_ != nullptr) {
    clock_saver_tick();
    return;
  }
  if (saver_img_ == nullptr) return;
  // Box == drawn size now (explicit size + STRETCH in set_saver_art).
  const int w = lv_obj_get_width(saver_img_);
  const int h = lv_obj_get_height(saver_img_);
  int x = lv_obj_get_x(saver_img_) + saver_vx_;
  int y = lv_obj_get_y(saver_img_) + saver_vy_;
  bool bounced = false;
  const ui::Band box = saver_box();
  if (x <= box.x) { x = box.x; saver_vx_ = -saver_vx_; bounced = true; }
  if (x + w >= box.x + box.w) { x = box.x + box.w - w; saver_vx_ = -saver_vx_; bounced = true; }
  if (y <= box.y) { y = box.y; saver_vy_ = -saver_vy_; bounced = true; }
  if (y + h >= box.y + box.h) { y = box.y + box.h - h; saver_vy_ = -saver_vy_; bounced = true; }
  if (bounced) {
    saver_color_i_ = (saver_color_i_ + 1) % kSaverColorCount;
    lv_obj_set_style_image_recolor(saver_img_,
                                   lv_color_hex(kSaverColors[saver_color_i_]), 0);
  }
  lv_obj_set_pos(saver_img_, x, y);
}

// ---- Clock idle screen (round glass) ----------------------------------------
// The round "Liquid Glass" Idle mockup: on black, faint brew/steam
// bezel tracks, the weekday and a large thin clock, and a glass orb with the
// brew temperature and machine state that drifts slowly round an ellipse
// below the clock. Like the artworks it is its OWN screen (the UI costs
// nothing while it is unloaded) at the per-board dim backlight. Burn-in: the
// orb laps every few minutes and the clock sways a few pixels, so no bright
// pixel stays put for hours.

void App::start_clock_saver() {
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };

  saver_prev_screen_ = lv_screen_active();
  saver_screen_ = lv_obj_create(nullptr);
  lv_obj_remove_style_all(saver_screen_);
  lv_obj_set_style_bg_color(saver_screen_, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(saver_screen_, LV_OPA_COVER, 0);
  lv_obj_add_flag(saver_screen_, LV_OBJ_FLAG_CLICKABLE);  // swallows the waking tap
  lv_obj_remove_flag(saver_screen_, LV_OBJ_FLAG_SCROLLABLE);
  lv_screen_load(saver_screen_);

  // Faint bezel tracks: brew (amber) left, steam (blue) right. Static.
  static constexpr struct { int start, end; uint32_t color; lv_opa_t opa; } kTracks[] = {
      {120, 240, 0xF2A24A, 85}, {300, 60, 0xA9D2FF, 70}};
  for (const auto& tr : kTracks) {
    lv_obj_t* arc = lv_arc_create(saver_screen_);
    lv_obj_remove_style_all(arc);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(arc, 2 * (at(372) + at(2)), 2 * (at(372) + at(2)));
    lv_obj_center(arc);
    lv_arc_set_rotation(arc, 0);
    lv_arc_set_bg_angles(arc, tr.start, tr.end);
    lv_arc_set_value(arc, lv_arc_get_min_value(arc));
    lv_obj_set_style_arc_width(arc, at(3), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, lv_color_hex(tr.color), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, tr.opa, LV_PART_MAIN);
  }

  saver_day_ = lv_label_create(saver_screen_);
  lv_obj_set_style_text_font(saver_day_, ui::font_dp(20), 0);
  lv_obj_set_style_text_color(saver_day_, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_text_opa(saver_day_, 140, 0);
  lv_obj_set_style_text_letter_space(saver_day_, ui::dp(2), 0);
  lv_label_set_text(saver_day_, "");

  saver_clock_ = lv_label_create(saver_screen_);
  lv_obj_set_style_text_font(saver_clock_, &font_outfit_hero, 0);
  lv_obj_set_style_text_color(saver_clock_, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_text_opa(saver_clock_, 225, 0);
  lv_obj_set_style_text_letter_space(saver_clock_, -at(6), 0);
  lv_label_set_text(saver_clock_, "--:--");

  // The orb: a glass marble with the amber glow showing through it (the
  // glow is its shadow, recoloured and spread).
  saver_orb_ = ui::glass::make_panel(saver_screen_, LV_RADIUS_CIRCLE, ui::glass::Tone::kClear);
  lv_obj_set_size(saver_orb_, at(124), at(124));
  lv_obj_set_style_shadow_color(saver_orb_, lv_color_hex(0xE8913E), 0);
  lv_obj_set_style_shadow_width(saver_orb_, at(70), 0);
  lv_obj_set_style_shadow_spread(saver_orb_, at(2), 0);
  lv_obj_set_style_shadow_offset_y(saver_orb_, at(6), 0);
  lv_obj_set_style_shadow_opa(saver_orb_, 190, 0);
  lv_obj_set_flex_flow(saver_orb_, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(saver_orb_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  saver_orb_temp_ = lv_label_create(saver_orb_);
  lv_obj_set_style_text_font(saver_orb_temp_, ui::font_dp(28), 0);
  saver_orb_state_ = lv_label_create(saver_orb_);
  lv_obj_set_style_text_font(saver_orb_state_, ui::font_dp(14), 0);
  lv_obj_set_style_text_opa(saver_orb_state_, 210, 0);

  // Initial placement; the tick only re-aligns when the sway moves them.
  lv_obj_align(saver_clock_, LV_ALIGN_TOP_MID, 0, at(232));
  lv_obj_align(saver_day_, LV_ALIGN_TOP_MID, 0, at(198));
  saver_clock_t0_ = lv_tick_get();
  clock_saver_tick();  // place + fill now, not a tick later
  // 10 Hz: the orb crawls a few px per second; faster would only redraw it
  // in place.
  saver_anim_ = lv_timer_create(on_saver_anim_timer, 100, this);
}

void App::clock_saver_tick() {
  if (saver_orb_ == nullptr) return;
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };
  constexpr float kTwoPi = 6.2831853f;
  const float t = static_cast<float>(lv_tick_elaps(saver_clock_t0_)) / 1000.0f;

  // Orb: one lap of a flat ellipse below the clock every 4 minutes.
  const float a = 0.9f + t * (kTwoPi / 240.0f);
  const int orb = at(124);  // its set size (get_width reads 0 before the first layout)
  const int ox = screen_.width / 2 + static_cast<int>(std::lround(at(190) * std::cos(a))) - orb / 2;
  const int oy = at(590) + static_cast<int>(std::lround(at(40) * std::sin(a))) - orb / 2;
  if (lv_obj_get_x(saver_orb_) != ox || lv_obj_get_y(saver_orb_) != oy)
    lv_obj_set_pos(saver_orb_, ox, oy);
  // Clock + weekday: a slow +-8 px sway (10-minute period).
  const int sway = static_cast<int>(std::lround(at(8) * std::sin(t * (kTwoPi / 600.0f))));
  if (lv_obj_get_style_x(saver_clock_, LV_PART_MAIN) != sway) {
    lv_obj_align(saver_clock_, LV_ALIGN_TOP_MID, sway, at(232));
    lv_obj_align(saver_day_, LV_ALIGN_TOP_MID, sway, at(198));
  }

  char buf[24];
  const core::WallTime now = clock_ != nullptr ? clock_->now() : core::WallTime{};
  if (now.valid) {
    int h = now.hour;
    if (!clock_->use_24h()) {  // 12-hour: no AM/PM on the idle clock
      h %= 12;
      if (h == 0) h = 12;
    }
    std::snprintf(buf, sizeof(buf), "%d:%02d", h, now.minute);
  } else {
    std::snprintf(buf, sizeof(buf), "--:--");
  }
  ui::set_text(saver_clock_, buf);
  if (now.date_valid) {
    // Sakamoto's day-of-week (0 = Sunday).
    static constexpr int kT[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    static constexpr const char* kDay[] = {"SUNDAY",   "MONDAY", "TUESDAY", "WEDNESDAY",
                                           "THURSDAY", "FRIDAY", "SATURDAY"};
    int y = now.year;
    if (now.month < 3) y -= 1;
    const int dow =
        (y + y / 4 - y / 100 + y / 400 + kT[(now.month - 1) % 12] + now.day) % 7;
    ui::set_text(saver_day_, kDay[dow]);
  } else {
    ui::set_text(saver_day_, "");
  }

  // Orb: brew temperature + the machine's state.
  const char* state = "Offline";
  if (machine_ != nullptr) {
    const core::MachineSnapshot m = machine_->snapshot();
    if (m.link == core::Link::Connected) {
      std::snprintf(buf, sizeof(buf), "%.0f°",
                    static_cast<double>(ui::temp_disp(m.brew_temp_c, display_->use_fahrenheit())));
      state = m.power != core::Power::On ? "Standby" : heating_ ? "Heating" : "Ready";
    } else {
      std::snprintf(buf, sizeof(buf), "--");
    }
  } else {
    std::snprintf(buf, sizeof(buf), "--");
  }
  ui::set_text(saver_orb_temp_, buf);
  ui::set_text(saver_orb_state_, state);
}

void App::pose_screensaver() {
  // Sim-only: force the saver on in the configured style (deterministic
  // position from start_screensaver) so a render can show it.
  screensaver_on_ = true;
  start_screensaver(settings_.screensaver_style);
}

// --- Ready alert -------------------------------------------------------------
// The end of a warm-up, on the glass: the screen wakes, turns the theme's
// Ready green with a big check, and the backlight breathes. Once per turn-on,
// at the chime's moment (core::ReadyChime), whatever the chime settings.
// Costs only while shown: five LVGL objects on the top layer and, where the
// backlight dims, one 40 ms lv_timer. Nothing redraws for the breath — it is
// all backlight.

namespace {

constexpr uint32_t kReadyAlertMs = 10u * 60u * 1000u;  // then it gives up
constexpr uint32_t kReadyBreathMs = 2000;              // one breath

void on_ready_alert_clicked(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->stop_ready_alert();
}

void on_ready_pulse(lv_timer_t* t) {
  static_cast<ui::App*>(lv_timer_get_user_data(t))->ready_pulse_tick();
}

}  // namespace

void App::start_ready_alert() {
  if (ready_alert_ != nullptr) return;
  // Wake first — reset LVGL's inactivity clock and let the idle poll take any
  // saver down and put the user's brightness back now, not on its next tick.
  // (A pending update notice opens there too; the alert is created after it,
  // so it lands on top.)
  lv_display_trigger_activity(nullptr);
  screensaver_tick();

  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  const lv_color_t ink = lv_color_hex(0x07140C);  // near-black: ~10:1 on the green
  lv_obj_t* bg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(ui::theme::ok()), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, 0);
  lv_obj_remove_flag(bg, LV_OBJ_FLAG_SCROLLABLE);
  // Swallows the dismissing tap, so it can't press whatever sits beneath.
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(bg, on_ready_alert_clicked, LV_EVENT_CLICKED, this);
  lv_obj_set_flex_flow(bg, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(bg, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(bg, d * 3 / 100, 0);

  // The check: one thick stroke with round ends, sized off the short side.
  const int cw = d * 30 / 100, ch = d * 19 / 100, stroke = d * 5 / 100, m = stroke / 2;
  ready_check_pts_[0] = {static_cast<lv_value_precise_t>(m),
                         static_cast<lv_value_precise_t>(m + ch * 52 / 100)};
  ready_check_pts_[1] = {static_cast<lv_value_precise_t>(m + cw * 36 / 100),
                         static_cast<lv_value_precise_t>(m + ch)};
  ready_check_pts_[2] = {static_cast<lv_value_precise_t>(m + cw),
                         static_cast<lv_value_precise_t>(m)};
  lv_obj_t* check = lv_line_create(bg);
  lv_line_set_points(check, ready_check_pts_, 3);
  lv_obj_set_size(check, cw + 2 * m, ch + 2 * m);
  lv_obj_set_style_line_width(check, stroke, 0);
  lv_obj_set_style_line_color(check, ink, 0);
  lv_obj_set_style_line_rounded(check, true, 0);

  lv_obj_t* word = lv_label_create(bg);
  lv_label_set_text(word, "Ready");
  lv_obj_set_style_text_font(word, ui::font_dp(48), 0);
  lv_obj_set_style_text_color(word, ink, 0);

  ready_alert_temps_ = lv_label_create(bg);
  lv_label_set_text(ready_alert_temps_, "");
  lv_obj_set_style_text_font(ready_alert_temps_, ui::font_dp(24), 0);
  lv_obj_set_style_text_color(ready_alert_temps_, ink, 0);
  lv_obj_set_style_text_opa(ready_alert_temps_, 200, 0);

  lv_obj_t* hint = lv_label_create(bg);
  lv_label_set_text(hint, "Tap to dismiss");
  lv_obj_set_style_text_font(hint, ui::font_dp(16), 0);
  lv_obj_set_style_text_color(hint, ink, 0);
  lv_obj_set_style_text_opa(hint, 150, 0);

  ready_alert_ = bg;
  ready_alert_since_ = lv_tick_get();
  ready_pulse_last_ = -1;
  if (machine_ != nullptr) ready_alert_poll(machine_->snapshot());  // fill the temps
  if (display_ != nullptr && display_->supports_brightness())
    ready_pulse_ = lv_timer_create(on_ready_pulse, 40, this);
}

void App::ready_alert_poll(const core::MachineSnapshot& state) {
  if (ready_alert_ == nullptr) return;
  // It says Ready, so it goes the moment that stops being true — standby, the
  // link dropping, a boiler heating again (steam switched on) — and when a
  // shot starts: someone is at the machine.
  const bool still_ready = state.link == core::Link::Connected &&
                           state.power == core::Power::On && !heating_;
  const bool shot = brew_ != nullptr && core::shot_in_flight(brew_->snapshot());
  if (!still_ready || shot || lv_tick_elaps(ready_alert_since_) >= kReadyAlertMs) {
    stop_ready_alert();
    return;
  }
  const bool f = display_ != nullptr && display_->use_fahrenheit();
  char t[64];
  if (state.steam_enabled) {
    std::snprintf(t, sizeof(t), "Brew %.1f°  •  Steam %.0f°",
                  static_cast<double>(ui::temp_disp(state.brew_temp_c, f)),
                  static_cast<double>(ui::temp_disp(state.boiler_temp_c, f)));
  } else {
    std::snprintf(t, sizeof(t), "Brew %.1f°",
                  static_cast<double>(ui::temp_disp(state.brew_temp_c, f)));
  }
  ui::set_text(ready_alert_temps_, t);
}

void App::ready_pulse_tick() {
  if (ready_alert_ == nullptr || display_ == nullptr) return;
  // A slow breath from the user's level down to ~30% of it and back, starting
  // bright. All backlight: the frame doesn't change, so nothing redraws.
  const int hi = settings_.brightness;
  int lo = hi * 30 / 100;
  if (lo < 10) lo = 10;
  const uint32_t ms = lv_tick_elaps(ready_alert_since_) % kReadyBreathMs;
  const float c = 0.5f + 0.5f * std::cos(2.0f * 3.14159265f * static_cast<float>(ms) /
                                         static_cast<float>(kReadyBreathMs));
  const int level = lo + static_cast<int>(std::lround(static_cast<float>(hi - lo) * c));
  if (level == ready_pulse_last_) return;
  ready_pulse_last_ = level;
  display_->set_backlight_live(level);
}

void App::stop_ready_alert() {
  if (ready_pulse_ != nullptr) {
    lv_timer_delete(ready_pulse_);
    ready_pulse_ = nullptr;
  }
  if (ready_alert_ == nullptr) return;
  // Async: usually called from the cover's own click event.
  lv_obj_delete_async(ready_alert_);
  ready_alert_ = nullptr;
  ready_alert_temps_ = nullptr;
  // Back to the user's brightness (live only — the stored level never moved).
  if (display_ != nullptr && !screensaver_on_)
    display_->set_screensaver(core::IDisplaySettings::SaverMode::kOff);
}

void App::pose_ready_alert() { start_ready_alert(); }

void App::open_checking_modal() {
  open_modal("Checking for updates", "Contacting the update server...");
}

void App::open_no_update_modal() {
  char head[96];
  std::snprintf(head, sizeof(head),
                "You're on the latest firmware (v%s).", fw::kVersion);
  lv_obj_t* card = open_modal("No update available", head);
  modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_update_later, this);
}

void App::open_update_modal() {
  if (updates_ == nullptr) return;
  const core::UpdateInfo info = updates_->info();
  if (info.version.empty()) return;

  char head[96];
  std::snprintf(head, sizeof(head), "%s is available - you have v%s.",
                info.version.c_str(), fw::kVersion);
  lv_obj_t* card = open_modal("Update available", head);

  // Scrollable release notes, same shell as the diagnostic-log viewer.
  lv_obj_t* box = lv_obj_create(card);
  lv_obj_remove_style_all(box);
  lv_obj_set_width(box, lv_pct(100));
  lv_obj_set_height(box, ui::layout_height(screen_) * 45 / 100);
  lv_obj_set_style_bg_color(box, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, ui::dp(6), 0);
  lv_obj_set_style_pad_all(box, ui::dp(8), 0);
  lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(box, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(box, LV_SCROLLBAR_MODE_AUTO);
  lv_obj_t* text = lv_label_create(box);
  lv_obj_set_width(text, lv_pct(100));
  lv_label_set_long_mode(text, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(text, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(text, ui::font_dp(12), 0);
  const std::string notes = sanitize_notes(info.notes);
  lv_label_set_text(text, notes.empty()
                              ? "(no release notes)"
                              : notes.c_str());

  lv_obj_t* hint = lv_label_create(card);
  lv_obj_set_width(hint, lv_pct(100));
  lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(hint, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(hint, ui::font_dp(12), 0);
  lv_label_set_text(hint,
                    "Or install from a computer at "
                    "jeewanghuman.github.io/Tondo - settings are kept. "
                    "Turn these notices off under Settings > Tondo > WiFi.");

  // Install now downloads the image and reboots into it (both BLE links are
  // parked for the download); Remind me later re-offers next check; Skip won't
  // offer this version again. The web flasher stays the fallback (hint above).
  lv_obj_t* row = modal_button_row(card);
  lv_obj_t* later = modal_button(row, "Remind me later", ui::theme::rail(),
                                 on_update_later, this);
  lv_obj_t* skip = modal_button(row, "Skip this version", ui::theme::card(),
                                on_update_skip, this);
  lv_obj_t* install = modal_button(row, "Install now", ui::theme::accent(),
                                   on_update_install, this);
  if (row != card) {
    for (lv_obj_t* b : {later, skip, install}) lv_obj_set_flex_grow(b, 1);
  }
}

void App::request_install() {
  if (updates_ == nullptr) return;
  const core::UpdateInfo info = updates_->info();
  if (info.version.empty()) { dismiss_modal(); return; }
  dismiss_modal();
  // The download can't run with the full display up (it fragments the DMA pool
  // the hosted radio needs). Hand off to device main, which reboots into the
  // early-boot install mode. Show a brief "restarting" note first.
  lv_obj_t* card = open_modal("Installing update",
      "Tondo will restart to install. The screen goes dark for about "
      "20 seconds - don't power off. It restarts on its own when done.");
  (void)card;
  lv_refr_now(nullptr);  // paint the notice before the handler reboots us
  if (install_handler_) install_handler_(info.version);
}

void App::skip_update() {
  if (updates_ != nullptr) updates_->skip_current();
  dismiss_modal();
}

void App::cycle_update_cadence() {
  if (updates_ == nullptr) return;
  // Off -> On boot -> Daily -> Hourly. The repeating modes only ever fire while
  // the screensaver is up (see main.cpp), so Hourly costs nothing during use.
  const int m = (updates_->check_cadence() + 1) % 4;
  updates_->set_check_cadence(m);
  static const char* kCadence[] = {"Off", "On boot", "Daily", "Hourly"};
  lv_label_set_text(settings_.update_check_value, kCadence[m]);
  sync_beta_row();
}

// The beta switch only means anything while checks are running, so it follows
// the cadence row: visible unless "Check for updates" reads Off. Turning checks
// off does NOT clear the channel — it comes back as the user left it.
void App::sync_beta_row() {
  if (settings_.beta_row == nullptr || updates_ == nullptr) return;
  if (updates_->check_cadence() == 0) {
    lv_obj_add_flag(settings_.beta_row, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(settings_.beta_row, LV_OBJ_FLAG_HIDDEN);
  }
}

void App::set_beta_updates(bool on) {
  if (updates_ != nullptr) updates_->set_beta_channel(on);
}

void App::manual_update_check() {
  if (updates_ == nullptr) return;
  // Needs the internet — no WiFi, nothing to check. Say so instead of spinning
  // on a check that can't reach anything.
  if (network_ == nullptr || network_->status() != core::NetState::Connected) {
    lv_obj_t* card = open_modal("No WiFi",
        "Connect to WiFi first (Settings > Tondo > WiFi), then check for "
        "updates.");
    modal_button(modal_button_row(card), "OK", ui::theme::rail(),
                 on_update_later, this);
    return;
  }
  // Live check, in place — mbedTLS is on PSRAM so TLS no longer starves the
  // radio, no restart needed. Ask the platform to run the fetch (main's loop
  // picks up the request and spawns the task) and watch for the result in
  // update_result_poll(); show a spinner meanwhile.
  manual_check_pending_ = true;
  manual_check_started_ = lv_tick_get();
  updates_->request_check();
  open_checking_modal();
}

// Poll the check task's result (called from the UI refresh). check_seq() bumps
// once per completed check; on a bump we show the outcome — the update modal
// when something's newer, and (for a user-initiated check only) an explicit
// "up to date" notice otherwise. An automatic boot check stays silent when
// there's nothing new.
void App::update_result_poll() {
  if (updates_ == nullptr) return;
  const int seq = updates_->check_seq();
  if (update_last_seq_ < 0) { update_last_seq_ = seq; return; }  // baseline

  // A manual check that never gets to run (WiFi up but no internet, so NTP
  // never syncs and the request stays pending) shouldn't spin forever.
  if (seq == update_last_seq_) {
    if (manual_check_pending_ &&
        lv_tick_elaps(manual_check_started_) > kManualCheckTimeoutMs) {
      manual_check_pending_ = false;
      dismiss_modal();
      lv_obj_t* card = open_modal("Couldn't check",
          "No response from the update server. Check the internet connection "
          "and try again.");
      modal_button(modal_button_row(card), "OK", ui::theme::rail(),
                   on_update_later, this);
    }
    return;
  }
  update_last_seq_ = seq;

  const bool manual = manual_check_pending_;
  manual_check_pending_ = false;
  if (manual) dismiss_modal();  // close the "Checking..." spinner

  // Never interrupt a live shot with a modal; try again on the next poll.
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) {
    if (manual) manual_check_pending_ = true;
    return;
  }

  // A check that couldn't reach the server (DNS/TLS/network) must NOT read as
  // "up to date". Tell the user we couldn't check (manual only); an automatic
  // boot check stays silent and tries again next boot.
  if (!updates_->last_check_ok()) {
    if (manual) {
      lv_obj_t* card = open_modal("Couldn't check",
          "No response from the update server. Check the internet connection "
          "and try again.");
      modal_button(modal_button_row(card), "OK", ui::theme::rail(),
                   on_update_later, this);
    }
    return;
  }

  const core::UpdateInfo info = updates_->info();
  if (info.available) {
    // A daily/boot notice that lands while the screensaver is up must NOT pop a
    // modal over the saver: it would replace the idle animation and read as the
    // machine waking itself. Defer it — screensaver_tick re-offers it the
    // moment the screen is woken. A manual check (the user is right there) is
    // never deferred.
    if (!manual && screensaver_on_) {
      update_notice_pending_ = true;
      return;
    }
    open_update_modal();
  } else if (manual) {
    open_no_update_modal();  // an explicit request always gets an answer
  }
}

void App::shot_button() {
  if (brew_ == nullptr) return;
  const core::BrewSnapshot b = brew_->snapshot();
  // A shot Tondo started itself: the pill reads Stop (update_home).
  if (b.soft_shot) {
    brew_->stop_shot();
    refresh();
    return;
  }
  // Guard against a tap sneaking through while the button is disabled mid-shot
  // (state applied on the 2 Hz refresh, so there's a small window).
  if (b.phase == core::ShotPhase::kBrewing || b.phase == core::ShotPhase::kSettling) return;
  if (b.phase == core::ShotPhase::kReview) {
    brew_->dismiss_review();  // back to live monitoring; graph resumes next tick
  } else {
    // Cycle the shot mode: Auto shot -> Shot detect -> Manual -> ... Auto is
    // only offered where the wired relay exists (elsewhere the snapshot's mode
    // never reads kAuto, so the cycle is just Detect <-> Manual).
    const bool auto_ok = b.paddle_hw && b.wired_setting;
    core::ShotMode next;
    switch (b.mode) {
      case core::ShotMode::kAuto:   next = core::ShotMode::kDetect; break;
      case core::ShotMode::kDetect: next = core::ShotMode::kManual; break;
      default:  next = auto_ok ? core::ShotMode::kAuto : core::ShotMode::kDetect; break;
    }
    brew_->set_shot_mode(next);
  }
  refresh();  // reflect the new button label/color immediately, not at the next 2 Hz
}

void App::set_wired_paddle(bool on) {
  if (brew_ == nullptr) return;
  brew_->set_wired_paddle(on);  // cancels any in-flight shot to kIdle
  // pump_scale_chart's phase tracking then returns a mid-shot/frozen plot to
  // the live sweep on its next pass; nothing else to clean up here.
  refresh();
}

void App::toggle_flow_units() { ui::toggle_flow_mode(home_); }

void App::show_toast(const char* msg) {
  dismiss_toast();
  lv_obj_t* card = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(card);
  lv_obj_set_width(card, lv_pct(88));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
  const bool compact = is_compact(screen_);
  // Above the compact bottom tab bar; over the graph's dead space elsewhere.
  lv_obj_align(card, LV_ALIGN_BOTTOM_MID, 0, -ui::dp(compact ? 50 : 16));
  if (ui::is_round(screen_)) {
    // Round: same spot relative to the content band (its bottom edge, over the
    // graph), at the band's width, so the card stays on the glass.
    const ui::Band b = ui::round_band(screen_);
    lv_obj_set_width(card, b.w * 88 / 100);
    lv_obj_align(card, LV_ALIGN_BOTTOM_MID, 0,
                 -(screen_.height - (b.y + b.h)) - ui::dp(16));
  }
  lv_obj_set_style_bg_color(card, lv_color_hex(ui::theme::card()), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(card, ui::dp(10), 0);
  lv_obj_set_style_border_width(card, ui::dp(2), 0);
  lv_obj_set_style_border_color(card, lv_color_hex(ui::theme::warn()), 0);
  lv_obj_set_style_pad_all(card, ui::dp(compact ? 8 : 12), 0);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(card, on_toast_clicked, LV_EVENT_CLICKED, this);
  lv_obj_t* l = lv_label_create(card);
  lv_label_set_text(l, msg);
  lv_obj_set_width(l, lv_pct(100));
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(l, ui::font_dp(compact ? 14 : 16), 0);
  toast_ = card;
  // Long enough to READ, not just notice — the refusal message is two
  // sentences and the reader just looked up from the paddle.
  toast_timer_ = lv_timer_create(on_toast_timeout, 7000, this);
}

// The paired scale's battery reaching the model's low mark
// (ScaleFeatures::battery_low_pct, where the Home readout turns red): one toast
// per connection. It waits for a free moment -- no shot under way, the screen
// awake, nothing else on the top layer -- so it never covers a live shot and
// is still there to read after a wake. A reconnect re-arms it (ScaleLink drops
// the level on every link edge, so a charged scale doesn't come back "low"),
// and so does a charge 10 points past the mark while connected, without
// re-firing on a reading that wobbles across it.
void App::scale_battery_poll() {
  if (scale_ == nullptr) return;
  const core::ScaleSnapshot s = scale_->snapshot();
  const core::ScaleFeatures f = scale_->features();
  if (!s.connected || !f.battery) {
    scale_batt_warned_ = scale_batt_pending_ = false;
    return;
  }
  if (!s.battery_valid) return;
  if (s.battery_pct > f.battery_low_pct) {
    if (s.battery_pct > f.battery_low_pct + 10) scale_batt_warned_ = false;
    scale_batt_pending_ = false;
    return;
  }
  if (!scale_batt_warned_) scale_batt_warned_ = scale_batt_pending_ = true;
  if (!scale_batt_pending_ || screensaver_on_ || modal_ != nullptr || dial_ != nullptr ||
      ready_alert_ != nullptr || toast_ != nullptr)
    return;
  if (brew_ != nullptr && brew_->snapshot().phase != core::ShotPhase::kIdle) return;
  scale_batt_pending_ = false;
  char msg[80];
  std::snprintf(msg, sizeof(msg), "Scale battery low (%d%%). Charge it soon.",
                s.battery_pct);
  show_toast(msg);
  play_cue(core::Cue::ScaleBatteryLow);
}

void App::dismiss_toast() {
  // Callable from the timeout timer's own callback — LVGL supports a timer
  // deleting itself mid-callback (same idiom as the flash countdowns).
  if (toast_timer_ != nullptr) {
    lv_timer_delete(toast_timer_);
    toast_timer_ = nullptr;
  }
  if (toast_ != nullptr) {
    lv_obj_delete(toast_);
    toast_ = nullptr;
  }
}

void App::pose_unwired_midshot(uint32_t shot_ms) {
  // Sim-only. Fill the ring exactly as unwired_ring_tick would have — absolute
  // stamps, raw grams (cup on the untared scale) — covering an 11 s quiet
  // baseline, then lever-on at now-shot_ms (9 s by default), flow onset (first
  // drip) 3 s later, a ~2 g/s pour since. Then run the handoff the
  // entering-brew branch runs at detection. A longer shot_ms parks the plot
  // past the 15 s window so the growth styles render squeezed.
  // The sim's lv_tick is nearly 0 at render time, so these absolute stamps
  // wrap negative — fine: every consumer diffs them modularly, exactly like a
  // device tick rollover mid-ring.
  const uint32_t now = lv_tick_get();
  const float baseline = 315.2f;
  const uint32_t t_lever = now - shot_ms, t_onset = t_lever + 3000;
  const uint32_t span_ms = shot_ms + 11000;  // 20 s at the default
  int kN = static_cast<int>(span_ms / 100);  // the ring's 100 ms cadence
  if (kN > ui::HomeWidgets::kShotCap) kN = ui::HomeWidgets::kShotCap;
  for (int i = 0; i < kN; ++i) {
    const uint32_t t = now - span_ms + static_cast<uint32_t>(i + 1) * 100;
    const int32_t since_onset = static_cast<int32_t>(t - t_onset);
    home_.shot_ts[i] = t;
    home_.shot_weights[i] =
        baseline +
        (since_onset > 0 ? 2.0f * static_cast<float>(since_onset) / 1000.0f : 0.0f);
    home_.shot_flows[i] = since_onset > 0 ? 2.0f : 0.0f;
  }
  home_.shot_n = kN;
  home_.shot_head = kN % ui::HomeWidgets::kShotCap;
  home_.unwired_ring = true;
  ui::enter_shot_plot_live(home_, t_lever, 3000, baseline);
}

void App::pump_scale_chart() {
  if (scale_ == nullptr) return;
  milk_tick();  // the Milk sheet follows the scale at its own rate (cheap no-op)

  // Sweep the flow graph left->right by wall-clock time (smooth regardless of the
  // sample rate); flow is derived from the streamed weight. Cheap no-op without a graph.
  const core::ScaleSnapshot snap = scale_->snapshot();

  // Shot lifecycle -> graph: clear the plot when a shot starts (it records exactly
  // one shot), freeze it during review (no ticking = the trace stays put), resume
  // after. The weight readout freezes with it, so pulling the cup during review
  // doesn't wipe the final weight off the display; it goes live again on reset.
  bool graph_frozen = false;
  const bool have_brew = brew_ != nullptr;
  core::BrewSnapshot bsnap{};
  if (have_brew) {
    bsnap = brew_->snapshot();
    // A paddle flip swallowed during review: point the user at the Reset
    // button (the flip did NOT start the machine — see BrewController).
    if (bsnap.review_reject_seq != brew_reject_seen_) {
      brew_reject_seen_ = bsnap.review_reject_seq;
      ui::flash_shot_button(home_);
    }
    // A paddle flip refused because the armed mode needs the scale (Auto shot
    // / Shot detect with no scale connected): the machine stayed off — say
    // why, on every layout (compact has no shot button to flash). The click
    // gives the flip an audible acknowledgement too.
    if (bsnap.scale_refuse_seq != scale_refuse_seen_) {
      scale_refuse_seen_ = bsnap.scale_refuse_seq;
      ui::play_button_press();
      char tb[128];
      std::snprintf(tb, sizeof(tb),
                    "Shot not started: %s needs the scale. Switch to Manual mode "
                    "to pull without one, or connect a scale.",
                    bsnap.mode == core::ShotMode::kAuto ? "Auto shot" : "Shot detect");
      show_toast(tb);
    }
    // Unwired stop-early signal: fire the pill flash once per shot, on the
    // controller's latch going high (see BrewSnapshot::stop_hint).
    if (bsnap.stop_hint && !stop_hint_seen_) {
      ui::flash_stop_hint(home_);
      if (!shot_near_played_) play_cue(core::Cue::ShotNear);  // "flip it now"
      shot_near_played_ = true;
    }
    stop_hint_seen_ = bsnap.stop_hint;
    const bool entering_brew =
        bsnap.phase == core::ShotPhase::kBrewing && shot_phase_ != core::ShotPhase::kBrewing;
    if (entering_brew) {
      play_cue(core::Cue::ShotStart);
      shot_near_played_ = false;
      if (bsnap.paddle_wired) {
        ui::begin_shot_plot(home_);  // dynamic-X plot owns the canvas for the shot
        // A tare was sent only if the baseline isn't already confirmed (the scale
        // wasn't pre-tared): the old weight samples are then in pre-tare units and
        // must go. Pre-tared shots keep the history -> rate is live from t=0.
        if (!bsnap.baseline_set) ui::reset_flow_history(home_);
      } else {
        // Unwired: the detector confirmed retroactively — pin the shot's retro
        // start on the UI clock (shot_ms is running, so now - shot_ms IS the
        // backdated start incl. the preinfusion lead-in) and hand the always-on
        // ring to the live shot plot: back-filled from pre-detection history,
        // rebased to shot start and shot grams, then fed live exactly like a
        // wired shot.
        unwired_shot_t0_ = lv_tick_get() - bsnap.shot_ms;
        ui::enter_shot_plot_live(
            home_, unwired_shot_t0_,
            static_cast<uint32_t>(bsnap.detect_lead_in_s) * 1000u,
            bsnap.start_weight_g);
        last_weight_g_ = -10000.0f;  // force the readout onto the net convention
      }
    } else if (home_.flow_shot_plot && bsnap.phase == core::ShotPhase::kIdle) {
      ui::end_shot_plot(home_);  // review dismissed/timed out -> live sweep
    } else if (bsnap.phase == core::ShotPhase::kReview &&
               shot_phase_ != core::ShotPhase::kReview) {
      if (bsnap.paddle_wired) {
        ui::finish_shot_plot(home_);  // flush the display lag before the freeze
      } else {
        if (home_.flow_shot_plot) {
          // The mid-shot handoff already rebased the ring (shot-relative
          // stamps, shot grams) — finish exactly like wired. Re-running
          // review_shot_plot would double-subtract the baseline and
          // double-shift the timestamps.
          ui::finish_shot_plot(home_);
        } else {
          // Handoff never happened (no canvas on this layout at detection):
          // the ring still holds absolute stamps and raw grams — one-shot,
          // shot-aligned repaint (through now, so the settle plateau shows).
          ui::review_shot_plot(
              home_, unwired_shot_t0_, lv_tick_get(),
              static_cast<uint32_t>(bsnap.detect_lead_in_s) * 1000u,
              bsnap.start_weight_g);
        }
        // The frozen weight readout must agree with the repainted plot: unwired
        // shots never tare, so the raw reading includes the cup — show the shot
        // grams (net of the detector's baseline) instead. The sentinel forces
        // the live writer to repaint the raw value on dismiss even if the scale
        // reading hasn't moved since the freeze.
        if (home_.scale_weight != nullptr && snap.connected) {
          char wb[16];
          std::snprintf(wb, sizeof(wb), "%.1f g",
                        static_cast<double>(snap.weight_g - bsnap.start_weight_g));
          lv_label_set_text(home_.scale_weight, wb);
          last_weight_g_ = -10000.0f;
        }
      }
      capture_shot_record(bsnap, snap);  // after the freeze: rings are shot-relative
    }
    // The stop-early flash must not outlive the shot it belongs to: the user
    // already flipped the paddle (that's what ended it) — kill any remaining
    // pulses the moment the phase leaves kBrewing.
    if (shot_phase_ == core::ShotPhase::kBrewing &&
        bsnap.phase != core::ShotPhase::kBrewing) {
      // A real end settles into review; a sub-minimum run (a rinse) drops
      // straight back to idle and isn't announced.
      if (bsnap.phase == core::ShotPhase::kSettling || bsnap.phase == core::ShotPhase::kReview)
        play_cue(core::Cue::ShotDone);
      ui::cancel_stop_flash(home_);
      // An aborted unwired shot flips the readout back from net to raw; the
      // sentinel forces that repaint even if the reading hasn't moved. (A
      // normal end goes to kSettling, where the net convention holds until
      // the review freeze writes its own sentinel. Harmless extra repaint
      // for wired shots.)
      last_weight_g_ = -10000.0f;
    }
    shot_phase_ = bsnap.phase;
    // Hold until the post-tare baseline is confirmed (the tare window's readings
    // are garbage — usually a ~200ms blink now); freeze during review. kSettling
    // keeps ticking so the drip tail settles to zero on-screen.
    if (bsnap.phase == core::ShotPhase::kBrewing && !bsnap.baseline_set) {
      graph_frozen = true;
    } else if (bsnap.phase == core::ShotPhase::kReview) {
      graph_frozen = true;
    }
  }
  if (!graph_frozen) {
    // Under the screensaver, stop feeding the VISIBLE graph. Measured on the
    // 4.3C: it invalidated a fixed 622x137 band (85K px) EVERY frame while
    // completely hidden behind the opaque saver -- four times the lion's own
    // 20K, and the real reason the saver cost 128ms/frame. Skipping the draw
    // (rather than hiding the screen) removes the work instead of deferring it
    // to wake, where a redraw backlog cost ~5s.
    //
    // The capture ring keeps running regardless: an unwired shot detected just
    // after wake still needs its lead-in samples to exist.
    const bool feed_ring = have_brew && !bsnap.paddle_wired;
    if (screensaver_on_) {
      if (feed_ring) ui::unwired_ring_tick(home_, snap);
    } else if (home_.flow_shot_plot) {
      ui::shot_plot_tick(home_, snap);
    } else {
      ui::flow_graph_tick(home_, snap);
      if (feed_ring) ui::unwired_ring_tick(home_, snap);
    }
  }

  // Weight readout: redraw the moment the cached snapshot carries a new value, so
  // the display runs at the scale's own notify rate (the snapshot is just the last
  // BLE notify). lv_label_set_text no-ops when the formatted text is unchanged.
  // Frozen during review (like the graph and the stopped timer): the label holds
  // the settled final weight even if the cup is pulled. On dismiss the change
  // check sees live-vs-held differ and the readout resets with the rest.
  const bool weight_frozen = have_brew && bsnap.phase == core::ShotPhase::kReview;
  if (home_.scale_weight != nullptr && !weight_frozen &&
      (snap.weight_g != last_weight_g_ || snap.connected != last_scale_connected_)) {
    last_weight_g_ = snap.weight_g;
    last_scale_connected_ = snap.connected;
    // Unwired shots never tare — show shot grams (net of the detector's
    // baseline) while one runs/settles, matching the shot plot. The change
    // check stays keyed on the RAW reading (net differs by a constant);
    // convention flips are forced by the sentinel writes at shot start/end.
    const float shown =
        snap.weight_g - (have_brew && core::unwired_net_weight(bsnap)
                             ? bsnap.start_weight_g
                             : 0.0f);
    char wb[16];
    if (snap.connected) std::snprintf(wb, sizeof(wb), "%.1f g", static_cast<double>(shown));
    else std::snprintf(wb, sizeof(wb), "-- g");
    lv_label_set_text(home_.scale_weight, wb);
    // Round glass: the shot ring follows the weight at the same rate.
    if (have_brew && snap.connected && bsnap.phase != core::ShotPhase::kIdle)
      ui::round_shot_progress(home_, shown, bsnap.target_weight_g);
    // "Nearly there", a few grams out (10 %, at least 3 g). Shot detect has
    // its own moment for it -- the stop hint, above -- so only the others.
    const float target = bsnap.target_weight_g;
    if (have_brew && snap.connected && !shot_near_played_ &&
        bsnap.phase == core::ShotPhase::kBrewing && bsnap.mode != core::ShotMode::kDetect &&
        target > 0.0f && shown >= target - (target * 0.1f > 3.0f ? target * 0.1f : 3.0f)) {
      shot_near_played_ = true;
      play_cue(core::Cue::ShotNear);
    }
  }

  if (have_brew) remote_feed(bsnap, snap);  // the phone's live shot graph

  // Shot timer: continuous (ms) value, so redraw on a fixed ~10 Hz cadence that
  // matches its 0.1 s display resolution — faster would render invisible changes.
  // Only while the ESP timer is the source (core::esp_shot_timer, shared with
  // update_home — unwired with detection off shows the scale's own timer).
  if (have_brew && core::esp_shot_timer(bsnap) && home_.shot_timer_label != nullptr) {
    const uint32_t t = lv_tick_get();
    if (t - scale_readout_tick_ >= 100) {
      scale_readout_tick_ = t;
      char sb[16];
      std::snprintf(sb, sizeof(sb), "%.1f s", static_cast<double>(bsnap.shot_ms) / 1000.0);
      lv_label_set_text(home_.shot_timer_label, sb);
    }
  }
}

void App::start_scan() {
  if (provisioner_ == nullptr) return;
  provisioner_->start_scan();
  settings_.last_count = -1;  // force the list to rebuild on next refresh
}

void App::save_scanned(int index) {
  if (provisioner_ == nullptr) return;
  const std::vector<core::ScanResult> results = provisioner_->scan_results();
  if (index < 0 || index >= static_cast<int>(results.size())) return;

  provisioner_->save_device(results[index]);  // saved; no token yet -> NeedsToken
  show_token_modal(/*fetch_failed=*/false);    // prompt the user to enter a token
}

void App::forget() {
  if (provisioner_ == nullptr) return;
  provisioner_->forget();
  settings_.last_count = -1;  // force a refresh of the settings view
}

void App::toggle_connection() {
  if (provisioner_ == nullptr) return;
  provisioner_->set_connect_enabled(!provisioner_->connect_enabled());
  update_settings_view();  // reflect the new label/colour immediately
}

lv_obj_t* App::open_modal(const char* title, const char* body) {
  lv_obj_t* card = open_modal_card(title);

  const bool modal_compact = is_compact(screen_);
  lv_obj_t* b = lv_label_create(card);
  lv_label_set_text(b, body);
  lv_obj_set_width(b, lv_pct(100));
  lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(b, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(b, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(b, ui::font_dp(modal_compact ? 14 : 16), 0);
  return card;
}

lv_obj_t* App::modal_button_row(lv_obj_t* card) {
  // Buttons side by side where they fit — stacked buttons sit too close and
  // invite fat-fingering the wrong one. Compact (2") keeps the column.
  if (is_compact(screen_)) return card;
  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, ui::dp(12), 0);
  return row;
}

lv_obj_t* App::open_modal_card(const char* title) {
  close_modal();
  lv_obj_t* bg = lv_obj_create(lv_layer_top());  // full-screen dimmed overlay
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_70, 0);
  fit_overlay_to_glass(bg, screen_);
  modal_ = bg;
  // Hide the underlying UI while the modal is up: it's fully covered by the
  // overlay anyway, and not rendering interactive background widgets avoids a
  // pathological LVGL redraw loop (and saves work — nothing behind is visible).
  if (tabview_ != nullptr) lv_obj_add_flag(tabview_, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t* card = lv_obj_create(bg);
  lv_obj_set_width(card, lv_pct(88));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
  lv_obj_center(card);
  lv_obj_set_style_bg_color(card, lv_color_hex(ui::theme::card()), 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(card, ui::dp(14), 0);
  lv_obj_set_style_pad_row(card, ui::dp(10), 0);
  if (ui::is_round(screen_)) ui::glass::glassify_tree(card);  // its rows: next refresh

  // Larger faces on the non-compact tiers: the WiFi/token instructions carry
  // an SSID + URL the user has to read across the room while holding a phone.
  const bool modal_compact = is_compact(screen_);
  lv_obj_t* t = lv_label_create(card);
  lv_label_set_text(t, title);
  lv_obj_set_style_text_color(t, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(t, ui::font_dp(modal_compact ? 20 : 24), 0);
  return card;
}

// Setup-portal instructions: a scannable WIFI: join QR next to the manual
// steps (kept for anyone who prefers to type — the ssid/url text is the same
// as before the QR existed). Scanning joins the phone to the AP; the captive
// portal DNS then pops the setup page on its own.
lv_obj_t* App::open_join_modal(const char* title, const char* ssid,
                               const char* url, const char* then_line) {
  lv_obj_t* card = open_modal_card(title);
  const bool compact = is_compact(screen_);

  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, ui::dp(compact ? 10 : 16), 0);

  // Standard WiFi-join QR payload (open network). The fixed SSID has no
  // chars that need the format's escaping.
  char wifi[64];
  std::snprintf(wifi, sizeof(wifi), "WIFI:T:nopass;S:%s;;", ssid);
  lv_obj_t* qr = lv_qrcode_create(row);
  lv_qrcode_set_size(qr, ui::dp(compact ? 92 : 128));
  lv_qrcode_set_dark_color(qr, lv_color_black());
  lv_qrcode_set_light_color(qr, lv_color_white());
  lv_qrcode_update(qr, wifi, std::strlen(wifi));
  // Light border = the quiet zone scanners need to find the code on the
  // dark card (the documented lv_qrcode approach).
  lv_obj_set_style_border_color(qr, lv_color_white(), 0);
  lv_obj_set_style_border_width(qr, ui::dp(6), 0);

  // No em-dash: the Montserrat builds only cover ASCII. Compact gets terse
  // copy — the full text wraps to ~8 lines beside the QR and overflows 240px.
  char body[256];
  if (compact) {
    std::snprintf(body, sizeof(body), "Scan to join, or connect to:\n%s\n%s\n%s",
                  ssid, url, then_line);
  } else {
    // The captive page usually pops up on its own after the QR join, but not
    // always (phone-side probe timing), so the address is the fallback for
    // BOTH paths, not just the manual-join one.
    std::snprintf(body, sizeof(body),
                  "Scan with your phone's camera to join. If the setup page "
                  "doesn't open by itself, open: %s\n\nOr join WiFi: %s\n"
                  "and open the same address.\n%s",
                  url, ssid, then_line);
  }
  lv_obj_t* b = lv_label_create(row);
  lv_label_set_text(b, body);
  lv_obj_set_flex_grow(b, 1);
  lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(b, LV_TEXT_ALIGN_LEFT, 0);
  lv_obj_set_style_text_color(b, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(b, ui::font_dp(compact ? 14 : 16), 0);
  return card;
}

void App::close_modal() {
  if (log_timer_ != nullptr) {  // log viewer: stop tailing before the widgets go
    lv_timer_delete(log_timer_);
    log_timer_ = nullptr;
  }
  log_box_ = nullptr;
  log_label_ = nullptr;
  // NOTE: reboot_timer_ is deliberately NOT torn down here. Once a restore has
  // replaced NVS the reboot is mandatory — the running app still holds the old
  // values in RAM — so the hold must survive anything that closes the notice
  // early (another modal opening over it, a theme rebuild).
  backup_wifi_switch_ = nullptr;  // all three live on the backup modal's card
  backup_token_switch_ = nullptr;
  backup_note_ = nullptr;
  grinder_notice_ = grinder_notice_text_ = grinder_start_btn_ = nullptr;
  if (modal_ != nullptr) {
    lv_obj_delete(modal_);
    modal_ = nullptr;
  }
  if (tabview_ != nullptr) lv_obj_remove_flag(tabview_, LV_OBJ_FLAG_HIDDEN);  // reveal the UI
  wifi_setup_shown_ = false;
}

// Settings > "Lock display for cleaning": a full-screen opaque overlay on the
// top layer swallows every touch for kCleanLockSecs so the glass can be wiped
// without pressing buttons. Auto-dismisses; there is deliberately no way to
// end it early by touch.
void App::start_clean_lock() {
  if (clean_lock_overlay_ != nullptr) return;  // already locked

  lv_obj_t* bg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, 0);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);  // eat touches (remove_style_all cleared it)
  lv_obj_set_flex_flow(bg, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(bg, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(bg, ui::dp(8), 0);
  clean_lock_overlay_ = bg;
  // Nothing behind the opaque overlay is visible; don't render it (same
  // reasoning as open_modal).
  if (tabview_ != nullptr) lv_obj_add_flag(tabview_, LV_OBJ_FLAG_HIDDEN);

  const bool compact = is_compact(screen_);
  lv_obj_t* t = lv_label_create(bg);
  lv_label_set_text(t, "Cleaning");
  lv_obj_set_style_text_color(t, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(t, ui::font_dp(compact ? 20 : 24), 0);

  clean_lock_count_ = lv_label_create(bg);
  lv_obj_set_style_text_color(clean_lock_count_, lv_color_hex(ui::theme::accent()), 0);
  lv_obj_set_style_text_font(clean_lock_count_, ui::font_dp(compact ? 40 : 48), 0);

  lv_obj_t* hint = lv_label_create(bg);
  lv_label_set_text(hint, "Touch disabled");
  lv_obj_set_style_text_color(hint, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(hint, ui::font_dp(compact ? 14 : 16), 0);

  clean_lock_t0_ = lv_tick_get();
  clean_lock_shown_s_ = -1;
  clean_lock_tick();  // paint "30" now, not a timer period later
  clean_lock_timer_ = lv_timer_create(on_clean_lock_timer, 250, this);
}

void App::clean_lock_tick() {
  if (clean_lock_overlay_ == nullptr) return;
  const uint32_t elapsed_ms = lv_tick_elaps(clean_lock_t0_);
  if (elapsed_ms >= static_cast<uint32_t>(kCleanLockSecs) * 1000u) {
    end_clean_lock();
    return;
  }
  const int remaining = kCleanLockSecs - static_cast<int>(elapsed_ms / 1000u);
  if (remaining != clean_lock_shown_s_) {
    clean_lock_shown_s_ = remaining;
    if (remaining <= 3) play_cue(core::Cue::CleanLockEnding, 70);  // 3, 2, 1
    lv_label_set_text_fmt(clean_lock_count_, "%d", remaining);
  }
}

void App::end_clean_lock() {
  if (clean_lock_timer_ != nullptr) {
    lv_timer_delete(clean_lock_timer_);
    clean_lock_timer_ = nullptr;
  }
  if (clean_lock_overlay_ != nullptr) {
    lv_obj_delete(clean_lock_overlay_);
    clean_lock_overlay_ = nullptr;
    clean_lock_count_ = nullptr;
  }
  // Reveal the UI again — unless a modal is up (it hides/reveals on its own).
  if (tabview_ != nullptr && modal_ == nullptr)
    lv_obj_remove_flag(tabview_, LV_OBJ_FLAG_HIDDEN);
}

// --- Backflush cleaning (Settings > Micra) ---------------------------------
// A full-screen mode like the cleaning lock, but interactive: it prompts for
// the blind filter, runs core's pulse sequence, and shows the cycle/countdown.
// The sequence itself lives in BrewController — this only starts, cancels, and
// reports it, so a UI teardown can never leave the group running.

void App::open_backflush() {
  if (brew_ == nullptr || bf_overlay_ != nullptr) return;
  close_modal();  // never stack this over another overlay

  const bool compact = is_compact(screen_);
  const bool xl = is_xl(screen_);
  const lv_font_t* body_font = ui::font_dp(compact ? 14 : xl ? 24 : 18);
  const lv_font_t* btn_font = ui::font_dp(compact ? 14 : xl ? 24 : 20);
  const int btn_h = ui::dp(compact ? 38 : xl ? 72 : 54);

  lv_obj_t* bg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_COVER, 0);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);  // swallow taps outside the buttons
  lv_obj_set_flex_flow(bg, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(bg, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(bg, ui::dp(compact ? 10 : 24), 0);
  lv_obj_set_style_pad_row(bg, ui::dp(compact ? 6 : 12), 0);
  fit_overlay_to_glass(bg, screen_);
  bf_overlay_ = bg;
  // Nothing behind an opaque overlay is visible; don't render it (same
  // reasoning as open_modal / the cleaning lock).
  if (tabview_ != nullptr) lv_obj_add_flag(tabview_, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t* title = lv_label_create(bg);
  lv_label_set_text(title, "Backflush cleaning");
  lv_obj_set_style_text_color(title, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(title, ui::font_dp(compact ? 20 : xl ? 36 : 28), 0);

  // Cycle counter + phase countdown: the whole point of the running screen, so
  // they get the biggest type on it.
  bf_cycle_label_ = lv_label_create(bg);
  lv_obj_set_style_text_color(bf_cycle_label_, lv_color_hex(ui::theme::accent()), 0);
  lv_obj_set_style_text_font(bf_cycle_label_, ui::font_dp(compact ? 24 : xl ? 48 : 40), 0);

  bf_phase_label_ = lv_label_create(bg);
  lv_obj_set_style_text_color(bf_phase_label_, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(bf_phase_label_, ui::font_dp(compact ? 16 : xl ? 28 : 22), 0);

  bf_msg_ = lv_label_create(bg);
  lv_obj_set_width(bf_msg_, lv_pct(compact ? 96 : 80));
  lv_label_set_long_mode(bf_msg_, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(bf_msg_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(bf_msg_, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(bf_msg_, body_font, 0);

  lv_obj_t* row = lv_obj_create(bg);
  lv_obj_remove_style_all(row);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, ui::dp(compact ? 8 : 16), 0);
  lv_obj_set_style_pad_top(row, ui::dp(compact ? 4 : 10), 0);

  auto big_button = [&](const char* text, uint32_t color, lv_event_cb_t cb,
                        lv_obj_t** out_label) {
    lv_obj_t* b = ui::make_button(row);
    lv_obj_set_height(b, btn_h);
    lv_obj_set_style_pad_hor(b, ui::dp(compact ? 14 : 28), 0);
    lv_obj_set_style_radius(b, ui::dp(12), 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
    lv_obj_set_style_opa(b, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, this);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_color(l, lv_color_hex(ui::theme::text()), 0);
    lv_obj_set_style_text_font(l, btn_font, 0);
    lv_obj_center(l);
    if (out_label != nullptr) *out_label = l;
    return b;
  };
  bf_go_btn_ = big_button("Go", ui::theme::accent(), on_backflush_go, &bf_go_label_);
  bf_cancel_btn_ = big_button("Cancel", ui::theme::alert(), on_backflush_cancel, nullptr);
  // Back always leaves the mode (stopping the sequence on its way out), so the
  // user is never trapped on this screen.
  bf_back_btn_ = big_button("Back", ui::theme::rail(), on_backflush_back, nullptr);

  // Reopening while a sequence runs (left and came back) picks it up live.
  bf_state_ = brew_->snapshot().backflush_active ? kBackflushRunning : kBackflushPrompt;
  if (bf_timer_ == nullptr) bf_timer_ = lv_timer_create(on_backflush_timer, 250, this);
  backflush_tick();  // paint the initial state now, not a tick later
  if (ui::is_round(screen_)) ui::glass::glassify_tree(bf_overlay_);  // over the black
}

void App::close_backflush() {
  if (brew_ != nullptr) brew_->cancel_backflush();  // never leave it running
  if (bf_timer_ != nullptr) {
    lv_timer_delete(bf_timer_);
    bf_timer_ = nullptr;
  }
  if (bf_overlay_ != nullptr) {
    lv_obj_delete(bf_overlay_);
    bf_overlay_ = nullptr;
    bf_msg_ = bf_cycle_label_ = bf_phase_label_ = nullptr;
    bf_go_btn_ = bf_go_label_ = bf_cancel_btn_ = bf_back_btn_ = nullptr;
  }
  if (tabview_ != nullptr && modal_ == nullptr)
    lv_obj_remove_flag(tabview_, LV_OBJ_FLAG_HIDDEN);
}

void App::backflush_go() {
  if (brew_ == nullptr) return;
  if (brew_->start_backflush()) bf_state_ = kBackflushRunning;
  backflush_tick();  // reflect the new state immediately
}

void App::backflush_cancel() {
  if (brew_ != nullptr) brew_->cancel_backflush();
  bf_state_ = kBackflushPrompt;  // back to the prompt, ready to run again
  backflush_tick();
}

void App::backflush_tick() {
  if (bf_overlay_ == nullptr || brew_ == nullptr) return;
  const core::BrewSnapshot b = brew_->snapshot();

  // The sequence ending on its own while we're showing "running" is either
  // completion or a takeover (a paddle flip, or the harness setting going off
  // mid-run) — the two deserve different words.
  if (bf_state_ == kBackflushRunning && !b.backflush_active) {
    bf_state_ = b.backflush_done ? kBackflushDone : kBackflushAborted;
    if (bf_state_ == kBackflushDone) play_cue(core::Cue::BackflushDone);
  }

  char cycle[32] = "";
  char phase[40] = "";
  const char* msg = "";
  const bool running = bf_state_ == kBackflushRunning;

  switch (bf_state_) {
    case kBackflushRunning:
      std::snprintf(cycle, sizeof(cycle), "Cycle %d of %d", b.backflush_cycle,
                    core::kBackflushCycles);
      std::snprintf(phase, sizeof(phase), "%s  %us",
                    b.backflush_on ? "Running" : "Pause",
                    static_cast<unsigned>((b.backflush_phase_ms + 999) / 1000));
      msg = "Leave the portafilter in place until the cycles finish.";
      break;
    case kBackflushDone:
      msg = "Backflush complete.\nRinse the basket, then run it again with "
            "plain water to clear any detergent.";
      break;
    case kBackflushAborted:
      msg = "Backflush stopped: the paddle was used, or the wired-paddle "
            "setting changed.";
      break;
    case kBackflushPrompt:
    default:
      if (!b.relay) {
        msg = "Backflushing needs the paddle harness. Turn on Wired paddle in "
              "Micra settings first.";
      } else if (!b.clean_ready) {
        msg = "Turn the machine on (and finish any shot) first.";
      } else {
        // Pulse length follows the Auto flush setting, so spell out what THIS
        // machine will actually do. Plain ASCII punctuation only: the bundled
        // Montserrat subset has no em-dash (it renders as a missing-glyph box).
        const uint32_t on_ms = core::flush_run_ms(b.flush_s);
        static char prompt[220];
        std::snprintf(prompt, sizeof(prompt),
                      "Fit the blind filter with cleaning detergent, then tap "
                      "Go.\n\n%d cycles of %us on, %us off. About %us total.\n"
                      "Pulse length follows Auto flush.",
                      core::kBackflushCycles,
                      static_cast<unsigned>(on_ms / 1000),
                      static_cast<unsigned>(core::kBackflushOffMs / 1000),
                      static_cast<unsigned>(core::kBackflushCycles *
                                            (on_ms + core::kBackflushOffMs) / 1000));
        msg = prompt;
      }
      break;
  }

  // Empty labels still occupy a line box; hide them so the idle screens don't
  // carry a gap where the running readout goes.
  auto set_or_hide = [](lv_obj_t* label, const char* text) {
    if (text[0] == '\0') {
      lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_label_set_text(label, text);
      lv_obj_remove_flag(label, LV_OBJ_FLAG_HIDDEN);
    }
  };
  set_or_hide(bf_cycle_label_, cycle);
  set_or_hide(bf_phase_label_, phase);
  lv_label_set_text(bf_msg_, msg);

  // Go and Cancel swap places by state; Back is always available.
  if (running) {
    lv_obj_add_flag(bf_go_btn_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(bf_cancel_btn_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(bf_go_btn_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(bf_cancel_btn_, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(bf_go_label_,
                      bf_state_ == kBackflushPrompt ? "Go" : "Run again");
    set_clickable(bf_go_btn_, b.clean_ready);
  }
}

void App::toggle_manual_flush() {
  if (brew_ == nullptr) return;
  brew_->toggle_manual_flush();
  refresh();  // flip the button to Stop (or back) now, not at the next 2 Hz tick
}

// Spinner shown while the pairing-mode token read runs (gives "it's working"
// feedback). Replaced by success (Home) or the token-choice modal on failure.
// Token-setup prompt: the machine's BLE token is issued by the La Marzocco cloud
// (get it with the lmtoken app) — it can't be read off the machine — so the only
// path is to enter it over WiFi. fetch_failed is kept for call-site symmetry.
void App::show_token_modal(bool /*fetch_failed*/) {
  lv_obj_t* card = open_modal(
      "Set up token",
      "This machine needs its Bluetooth token. Get it with the lmtoken app, "
      "then enter it over WiFi.");
  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  modal_button(row, "Enter token", ui::theme::accent(), on_token_wifi, this);
  modal_button(row, "Cancel", ui::theme::rail(), on_token_cancel, this);
}

void App::show_wifi_modal() {
  lv_obj_t* card =
      open_join_modal("Enter token over WiFi", provisioner_->setup_ssid(),
                      provisioner_->setup_url(), "then paste your token");
  modal_button(card, "Cancel", ui::theme::rail(), on_wifi_cancel, this);
  wifi_setup_shown_ = true;
}

void App::open_token_setup() { show_token_modal(/*fetch_failed=*/false); }

void App::start_token_setup() {
  if (provisioner_ == nullptr) return;
  close_modal();
  provisioner_->start_token_setup();
  show_wifi_modal();
}

void App::cancel_token_setup() {
  if (provisioner_ != nullptr) provisioner_->stop_token_setup();
  close_modal();
}

void App::set_wifi_enabled(bool on) {
  if (network_ != nullptr) network_->set_enabled(on);
  update_settings_view();  // refresh the status line right away
}

void App::show_wifi_setup_modal() {
  if (network_ == nullptr) return;
  lv_obj_t* card =
      open_join_modal("Set up WiFi", network_->setup_ssid(), network_->setup_url(),
                      "then enter your home network name + password");
  modal_button(card, "Cancel", ui::theme::rail(), on_wifi_setup_cancel, this);
  wifi_portal_shown_ = true;
}

void App::start_wifi_setup() {
  if (network_ == nullptr) return;
  close_modal();
  network_->begin_setup_portal();
  show_wifi_setup_modal();
}

void App::cancel_wifi_setup() {
  if (network_ != nullptr) network_->stop_setup_portal();
  wifi_portal_shown_ = false;
  close_modal();
}

void App::forget_wifi() {
  if (network_ != nullptr) network_->forget();
  update_settings_view();  // syncs the enable switch off too
}

void App::timezone_select(int index) {
  if (network_ == nullptr || index < 0 || index >= ui::kTimezoneCount) return;
  network_->set_timezone(ui::kTimezones[index].posix);
}

void App::set_ntp_enabled(bool on) {
  if (network_ != nullptr) network_->set_ntp_enabled(on);
}

void App::dismiss_modal() { close_modal(); }

void App::select_settings_section(int section) {
  commit_temp_edits();  // write pending edits from the section we're leaving
  settings_select_section(settings_, section);
  if (section == kSectionDeviceTime) seed_time_controls();  // show the current time
  update_about_view();
}

void App::select_stats_section(int section) {
  stats_select_section(stats_, section);
  update_stats_view();
}

void App::set_history_filter(int year_month) {
  if (year_month == stats_.history_filter_ym) return;
  stats_.history_filter_ym = year_month;
  update_history_view();
}

void App::update_history_view() {
  if (shots_ == nullptr || stats_.history_box == nullptr) return;

  // Prerequisites: storage and a real calendar date (records are stamped from
  // now_unix). Without either, the section is a how-to card instead of data.
  if (!shots_->available()) {
    // Distinguish "empty slot" from "card we can't use" — the store probes
    // an unmountable card's boot sector and names its filesystem.
    const core::StorageInfo si = shots_->storage();
    if (si.state == core::MediumState::kBadFormat) {
      char msg[160];
      std::snprintf(msg, sizeof(msg),
                    "This SD card is %s-formatted, which isn't supported.\n"
                    "Reformat it as FAT32 to record shot history.",
                    si.fs_type[0] != '\0' && si.fs_type[0] != '?'
                        ? si.fs_type
                        : "not FAT32");
      ui::history_show_guidance(stats_, msg);
    } else {
      ui::history_show_guidance(
          stats_,
          "Insert a FAT32-formatted SD card to record shot history.\n"
          "Each finished shot is saved with its stats and graph.");
    }
    return;
  }
  // An unset clock does NOT block viewing — stored shots carry their own
  // timestamps (NTP can take minutes after a cold boot). It only blocks
  // CAPTURE (which gates on now_unix itself); the footer says so below.
  const core::WallTime now_wall = clock_ != nullptr ? clock_->now() : core::WallTime{};
  ui::history_show_content(stats_);

  const int64_t now_unix = clock_ != nullptr ? clock_->now_unix() : 0;
  const core::ShotStats st = shots_->stats(now_unix);
  char b[24];
  std::snprintf(b, sizeof(b), "%d", st.total);
  lv_label_set_text(stats_.hist_stat_total, b);
  // After a stats reset the Total card says so ("Since 6/15/26") — the list
  // below still shows everything, only the headline numbers restarted.
  if (stats_.hist_stat_total_cap != nullptr) {
    const int64_t since = shots_->stats_since();
    if (since > 0) {
      const time_t t = static_cast<time_t>(since);
      struct tm tm;
      localtime_r(&t, &tm);
      char cap[20];
      std::snprintf(cap, sizeof(cap), "Since %d/%d/%02d", tm.tm_mon + 1,
                    tm.tm_mday, (tm.tm_year + 1900) % 100);
      lv_label_set_text(stats_.hist_stat_total_cap, cap);
    } else {
      lv_label_set_text(stats_.hist_stat_total_cap,
                        is_compact(screen_) ? "Shots" : "Total shots");
    }
  }
  if (st.acc_lifetime_pct > 0.0f)
    std::snprintf(b, sizeof(b), "%.1f%%", static_cast<double>(st.acc_lifetime_pct));
  else
    std::snprintf(b, sizeof(b), "-");
  lv_label_set_text(stats_.hist_stat_life, b);
  if (st.acc_30d_pct > 0.0f)
    std::snprintf(b, sizeof(b), "%.1f%%", static_cast<double>(st.acc_30d_pct));
  else
    std::snprintf(b, sizeof(b), "-");
  lv_label_set_text(stats_.hist_stat_30, b);

  // Footer center: normally the browse URL (only while the station is
  // connected — the IP means nothing otherwise). An unset clock takes the
  // slot over as a warning: new shots are NOT being recorded until it's set.
  if (stats_.history_url_label != nullptr) {
    if (!now_wall.date_valid) {
      lv_label_set_text(stats_.history_url_label,
                        "Clock not set - new shots won't be saved");
      lv_obj_set_style_text_color(stats_.history_url_label,
                                  lv_color_hex(ui::theme::alert()), 0);
    } else if (network_ != nullptr &&
               network_->status() == core::NetState::Connected &&
               network_->ip()[0] != '\0') {
      char url[48];
      std::snprintf(url, sizeof(url), "View at http://%s", network_->ip());
      lv_label_set_text(stats_.history_url_label, url);
      lv_obj_set_style_text_color(stats_.history_url_label,
                                  lv_color_hex(ui::theme::muted()), 0);
    } else {
      lv_label_set_text(stats_.history_url_label, "");
    }
    lv_obj_align(stats_.history_url_label, LV_ALIGN_CENTER, 0, 0);  // re-center
  }

  // Capacity footer (updates every pass — the cache is cheap to read). FULL
  // is loud: saves are being dropped and the user should know why.
  if (stats_.history_sd_label != nullptr) {
    const core::StorageInfo si = shots_->storage();
    if (si.total_bytes == 0) {
      lv_label_set_text(stats_.history_sd_label, "");
    } else if (si.full) {
      lv_label_set_text(stats_.history_sd_label,
                        "SD card FULL - shots are not being saved");
      lv_obj_set_style_text_color(stats_.history_sd_label,
                                  lv_color_hex(ui::theme::alert()), 0);
    } else {
      char cap[64];
      auto fmt_gb = [](uint64_t bytes, char* out, size_t n) {
        if (bytes >= 1000000000ull)
          std::snprintf(out, n, "%.1f GB", static_cast<double>(bytes) / 1e9);
        else
          std::snprintf(out, n, "%u MB",
                        static_cast<unsigned>(bytes / 1000000ull));
      };
      char free_s[20], total_s[20];
      fmt_gb(si.free_bytes, free_s, sizeof(free_s));
      fmt_gb(si.total_bytes, total_s, sizeof(total_s));
      std::snprintf(cap, sizeof(cap), "SD card: %s free of %s", free_s, total_s);
      lv_label_set_text(stats_.history_sd_label, cap);
      lv_obj_set_style_text_color(stats_.history_sd_label,
                                  lv_color_hex(ui::theme::muted()), 0);
    }
    lv_obj_align(stats_.history_sd_label,
                 ui::is_round(screen_) ? LV_ALIGN_CENTER : LV_ALIGN_RIGHT_MID, 0, 0);
  }

  // Rebuild the month filter + rows only when the data or filter changed —
  // this runs on the 2 Hz refresh while the tab is visible.
  if (shots_->count() == hist_built_count_ &&
      stats_.history_filter_ym == hist_built_filter_)
    return;
  hist_built_count_ = shots_->count();
  hist_built_filter_ = stats_.history_filter_ym;

  // One pass over the summaries (paged, newest first): collect the distinct
  // months that have shots (for the calendar filter) and the rows matching
  // the active month. The row cap keeps LVGL's widget count sane; the month
  // filter is how a long history stays navigable without deep scrolling.
  constexpr int kMaxRows = 60;
  constexpr int kMaxMonths = 60;  // 5 years of distinct months — plenty
  constexpr int kPage = 16;
  const int filter_ym = stats_.history_filter_ym;
  int months[kMaxMonths];
  int n_months = 0;
  bool filter_month_seen = filter_ym == 0;
  core::ShotSummary page[kPage];
  int offset = 0, rows = 0;
  bool truncated = false;

  ui::history_clear_rows(stats_);
  for (;;) {
    const int n = shots_->list(page, kPage, offset);
    if (n == 0) break;
    offset += n;
    for (int i = 0; i < n; ++i) {
      const core::ShotSummary& s = page[i];
      const int ym = shot_month_key(s.unix_time);
      // Newest-first input keeps this ordered; dedupe against the last entry.
      if (n_months < kMaxMonths && (n_months == 0 || months[n_months - 1] != ym))
        months[n_months++] = ym;
      if (ym == filter_ym) filter_month_seen = true;

      if (filter_ym != 0 && ym != filter_ym) continue;
      if (rows >= kMaxRows) {
        truncated = true;
        continue;  // keep scanning: the month list needs the full history
      }
      char when[40];
      ui::format_shot_datetime(when, sizeof(when), s.unix_time,
                               clock_ != nullptr && clock_->use_24h(),
                               !is_compact(screen_));
      char result_txt[24], diff_txt[16], dur_txt[12], mode_txt[24];
      std::snprintf(dur_txt, sizeof(dur_txt), "%us",
                    static_cast<unsigned>((s.duration_ms + 500) / 1000));
      ui::format_shot_mode_tag(mode_txt, sizeof(mode_txt), s,
                               ui::shot_mode_tag_glyph_only(screen_));
      uint32_t diff_color = ui::theme::muted();
      if (s.target_g > 0.0f) {
        std::snprintf(result_txt, sizeof(result_txt), "%.1f/%.0fg",
                      static_cast<double>(s.final_g),
                      static_cast<double>(s.target_g));
        const float diff = s.final_g - s.target_g;
        std::snprintf(diff_txt, sizeof(diff_txt), "(%+.1f)",
                      static_cast<double>(diff));
        // At-a-glance verdict: within 2 g of target reads good, beyond warns.
        diff_color = (diff < 0 ? -diff : diff) <= 2.0f ? ui::theme::ok()
                                                       : ui::theme::warn();
      } else {
        std::snprintf(result_txt, sizeof(result_txt), "%.1fg",
                      static_cast<double>(s.final_g));
        diff_txt[0] = '\0';
      }
      lv_obj_t* row = ui::history_add_row(stats_, when, mode_txt, result_txt,
                                          diff_txt, diff_color, dur_txt,
                                          screen_);
      lv_obj_set_user_data(row, reinterpret_cast<void*>(static_cast<uintptr_t>(s.id)));
      lv_obj_add_event_cb(row, on_history_row, LV_EVENT_CLICKED, this);
      ++rows;
    }
  }

  // A filter pointing at a month that no longer exists falls back to All.
  if (!filter_month_seen) {
    stats_.history_filter_ym = 0;
    hist_built_filter_ = -1;  // force a rebuild on the next pass
  }

  // Calendar filter: "All" + one button per month with shots, newest first.
  ui::history_clear_filter_buttons(stats_);
  if (stats_.history_filter_list != nullptr) {
    lv_obj_t* all = ui::history_add_filter_button(
        stats_, "All", stats_.history_filter_ym == 0, screen_);
    if (all != nullptr) {
      lv_obj_set_user_data(all, nullptr);  // ym 0
      lv_obj_add_event_cb(all, on_history_filter, LV_EVENT_CLICKED, this);
    }
    for (int i = 0; i < n_months; ++i) {
      char label[16];
      std::snprintf(label, sizeof(label), "%s %d", kMonthNames[months[i] % 100 - 1],
                    months[i] / 100);
      lv_obj_t* btn = ui::history_add_filter_button(
          stats_, label, stats_.history_filter_ym == months[i], screen_);
      if (btn == nullptr) continue;
      lv_obj_set_user_data(btn,
                           reinterpret_cast<void*>(static_cast<uintptr_t>(months[i])));
      lv_obj_add_event_cb(btn, on_history_filter, LV_EVENT_CLICKED, this);
    }
  }

  if (rows == 0) {
    lv_obj_t* none = lv_label_create(stats_.history_list);
    lv_label_set_text(none, filter_ym == 0 ? "No shots recorded yet"
                                           : "No shots in this month");
    lv_obj_set_style_text_color(none, lv_color_hex(ui::theme::muted()), 0);
    lv_obj_set_style_text_font(none, ui::font_dp(is_compact(screen_) ? 14 : 18), 0);
  } else if (truncated) {
    lv_obj_t* more = lv_label_create(stats_.history_list);
    lv_label_set_text(more, "Showing the latest 60");
    lv_obj_set_style_text_color(more, lv_color_hex(ui::theme::muted()), 0);
    lv_obj_set_style_text_font(more, ui::font_dp(is_compact(screen_) ? 12 : 14), 0);
    lv_obj_set_style_pad_ver(more, ui::dp(8), 0);
  }
}

void App::capture_shot_record(const core::BrewSnapshot& bsnap,
                              const core::ScaleSnapshot& snap) {
  if (shots_ == nullptr || !shots_->available()) return;
  const int64_t now_unix = clock_ != nullptr ? clock_->now_unix() : 0;
  if (now_unix == 0) return;  // no real date -> nothing sane to stamp

  if (shot_capture_ == nullptr) return;
  core::ShotRecord& r = *shot_capture_;
  r.n_samples = ui::export_shot_series(home_, r.samples,
                                       core::ShotRecord::kSampleCap);
  if (r.n_samples < 2) return;  // scale dark the whole shot -> nothing to keep

  // Wired shots tare at start (weight_g is already net); unwired shots never
  // tare, so subtract the detector's untared baseline — same convention as the
  // frozen review readout above.
  const float final_g =
      snap.weight_g - (bsnap.paddle_wired ? 0.0f : bsnap.start_weight_g);
  r.summary.id = 0;  // store-assigned
  r.summary.unix_time = now_unix;
  r.summary.duration_ms = bsnap.shot_ms;
  // Manual-mode shots have no target to score against; store 0 = untargeted.
  r.summary.target_g =
      bsnap.mode == core::ShotMode::kManual ? 0.0f : bsnap.target_weight_g;
  r.summary.final_g = final_g;
  r.summary.avg_gps = bsnap.shot_ms > 0
                          ? final_g / (static_cast<float>(bsnap.shot_ms) / 1000.0f)
                          : 0.0f;
  r.summary.mode = bsnap.mode;
  r.summary.wired = bsnap.paddle_wired;
  shots_->save(r);
  // The History list notices count() changed on its next visible refresh.
}

// --- Settings > Tondo > Backup ----------------------------------------------
// Settings live in NVS, which does not travel with the card the shot history is
// on: swap the hardware and every shot survives while every preference is lost.
// These two buttons copy the settings to the card and back. Both confirm, and
// both confirmations say the thing the user can't see: what plaintext lands on
// a card they may carry around, and that a restore REPLACES rather than merges.


void App::open_backup_modal() {
  if (backup_ == nullptr) return;
  const core::BackupInfo info = backup_->info();
  if (!info.medium_ready) {
    lv_obj_t* card = open_modal("No card", "Insert the memory card to back up "
                                           "your settings.");
    modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_backup_cancel, this);
    return;
  }

  // Both credentials default IN: the point of a backup is a replacement that
  // works. Either can be left out, and the warning above says why you might.
  backup_include_wifi_ = true;
  backup_include_token_ = true;
  const bool compact = is_compact(screen_);
  lv_obj_t* card = open_modal(
      "Back up settings?",
      compact ? "Written to the card as plain text - keep the card safe."
              : "Every setting is written to the card as Tondo/settings.txt, "
                "in plain text. Anyone with the card can read what it holds.");

  // The switches sit IN the confirmation, not on the page behind it: the choice
  // is about what THIS write puts on the card, and it only means anything next
  // to the sentence explaining why you might say no.
  auto credential_switch = [&](const char* label, lv_event_cb_t cb) {
    lv_obj_t* row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_t* lbl = lv_label_create(row);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ui::theme::text()), 0);
    lv_obj_set_style_text_font(lbl, ui::font_dp(compact ? 14 : 16), 0);
    lv_obj_t* sw = lv_switch_create(row);
    lv_obj_add_state(sw, LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, this);
    return sw;
  };
  backup_wifi_switch_ = credential_switch("Include WiFi network", on_backup_wifi_switch);
  backup_token_switch_ =
      credential_switch("Include Micra pairing token", on_backup_token_switch);

  // One line under both switches, rewritten as they flip: it names what the
  // replacement will need setting up by hand (see update_backup_note).
  backup_note_ = lv_label_create(card);
  lv_obj_set_width(backup_note_, lv_pct(100));
  lv_label_set_long_mode(backup_note_, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(backup_note_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(backup_note_, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(backup_note_, ui::font_dp(compact ? 12 : 14), 0);
  update_backup_note();

  lv_obj_t* brow = modal_button_row(card);
  modal_button(brow, "Back up", ui::theme::accent(), on_backup_confirm, this);
  modal_button(brow, "Cancel", ui::theme::rail(), on_backup_cancel, this);
}

// Sim only: age the working notice past its floor so a render can show the
// outcome dialog without ticks having to pass.
void App::pose_backup_result() {
  backup_started_ms_ = lv_tick_get() - kWorkingFloorMs - 1;
  backup_result_poll();
}

// Hold expired: paint one last frame (the reboot can land mid-refresh
// otherwise) and go. A REAL reboot — the restored values are read at boot.
void App::reboot_after_restore() {
  reboot_timer_ = nullptr;  // one-shot: LVGL deletes it after this callback
  lv_refr_now(nullptr);
  reboot_device();
}

void App::set_backup_include_wifi(bool on) {
  backup_include_wifi_ = on;
  // Sync the switch too: this is also how the sim poses an opted-out state
  // (a programmatic state change fires no VALUE_CHANGED, so no feedback loop).
  if (backup_wifi_switch_ != nullptr) {
    if (on) lv_obj_add_state(backup_wifi_switch_, LV_STATE_CHECKED);
    else lv_obj_remove_state(backup_wifi_switch_, LV_STATE_CHECKED);
  }
  update_backup_note();
}

void App::set_backup_include_token(bool on) {
  backup_include_token_ = on;
  if (backup_token_switch_ != nullptr) {
    if (on) lv_obj_add_state(backup_token_switch_, LV_STATE_CHECKED);
    else lv_obj_remove_state(backup_token_switch_, LV_STATE_CHECKED);
  }
  update_backup_note();
}

// What a replacement restored from this backup would still need done by hand.
// Silent when both credentials are in — there is nothing to warn about then.
void App::update_backup_note() {
  if (backup_note_ == nullptr) return;
  const bool wifi = backup_include_wifi_, token = backup_include_token_;
  if (wifi && token) {
    lv_label_set_text(backup_note_,
                      "Your WiFi password and pairing token go on the card.");
  } else if (wifi) {
    lv_label_set_text(backup_note_,
                      "Left out: the pairing token. Pair with the machine "
                      "again on the replacement.");
  } else if (token) {
    lv_label_set_text(backup_note_,
                      "Left out: WiFi. Set the network up again on the "
                      "replacement.");
  } else {
    lv_label_set_text(backup_note_,
                      "Left out: WiFi and the pairing token. Set both up again "
                      "on the replacement.");
  }
}

void App::confirm_backup() {
  if (backup_ == nullptr) return;
  backup_->request_backup(backup_include_wifi_, backup_include_token_);
  backup_pending_ = true;
  backup_started_ms_ = lv_tick_get();
  open_modal("Backing up", "Writing settings to the card...");
}

void App::open_restore_modal() {
  if (backup_ == nullptr) return;
  const core::BackupInfo info = backup_->info();
  if (!info.medium_ready || !info.file_present) {
    lv_obj_t* card = open_modal(
        "Nothing to restore",
        info.medium_ready ? "This card has no settings backup on it."
                          : "Insert the memory card holding the backup.");
    modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_backup_cancel, this);
    return;
  }
  char stamp[32];
  format_stamp(stamp, sizeof(stamp), info.saved_unix);

  // Refused, not merged: an older build indexes stored enums into fixed arrays,
  // so a value written by newer firmware can be an out-of-bounds read here.
  if (info.newer_firmware) {
    char body[192];
    std::snprintf(body, sizeof(body),
                  "This backup was written by firmware %s, which is newer than "
                  "the firmware on this Tondo. Update first, then restore.",
                  info.version.c_str());
    lv_obj_t* card = open_modal("Backup is too new", body);
    modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_backup_cancel, this);
    return;
  }

  // Name what the backup leaves out, so "restored" doesn't come as a surprise
  // when the machine won't pair or the network is gone after the restart.
  const char* missing = info.has_wifi && info.has_token ? ""
                        : info.has_token ? "\nIt has no WiFi network - set that "
                                           "up after the restart."
                        : info.has_wifi  ? "\nIt has no pairing token - pair "
                                           "with the machine again after the restart."
                                         : "\nIt has no WiFi network or pairing "
                                           "token - set both up after the restart.";
  char body[384];
  std::snprintf(body, sizeof(body),
                "Replaces every setting on this Tondo with the backup from "
                "%s (firmware %s).\nAnything the backup doesn't cover returns "
                "to its default.%s\n\nTondo restarts when it's done.",
                stamp, info.version.c_str(), missing);
  lv_obj_t* card = open_modal("Restore settings?", body);
  lv_obj_t* brow = modal_button_row(card);
  modal_button(brow, "Restore", ui::theme::warn(), on_restore_confirm, this);
  modal_button(brow, "Cancel", ui::theme::rail(), on_backup_cancel, this);
}

void App::confirm_restore() {
  if (backup_ == nullptr) return;
  backup_->request_restore();
  backup_pending_ = true;
  backup_started_ms_ = lv_tick_get();
  open_modal("Restoring", "Reading settings from the card...");
}

// Watches the port for the outcome of a request and swaps the working modal for
// the result. Called from refresh(), and not before the working notice has had
// its kWorkingFloorMs on screen.
void App::backup_result_poll() {
  if (!backup_pending_ || backup_ == nullptr) return;
  const core::BackupState st = backup_->state();
  if (st == core::BackupState::kBusy || st == core::BackupState::kIdle) return;
  if (lv_tick_elaps(backup_started_ms_) < kWorkingFloorMs) return;  // let it be read
  backup_pending_ = false;
  const bool restore = backup_->last_op() == core::BackupOp::kRestore;
  const std::string detail = backup_->message();

  if (st == core::BackupState::kFailed) {
    lv_obj_t* card = open_modal(restore ? "Restore failed" : "Backup failed",
                                detail.empty() ? "The card could not be read."
                                               : detail.c_str());
    modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_backup_cancel, this);
    return;
  }

  if (restore) {
    // No button: the restart IS the acknowledgement, and a settings-restored
    // device must not keep running with the old values in RAM. It waits
    // kRestoreHoldMs first so the notice can actually be read.
    open_modal("Settings restored", "Tondo is restarting...");
    if (reboot_timer_ == nullptr) {
      reboot_timer_ = lv_timer_create(on_restore_hold_done, kRestoreHoldMs, this);
      lv_timer_set_repeat_count(reboot_timer_, 1);
    }
    return;
  }
  char body[192];
  std::snprintf(body, sizeof(body),
                "%s%sCard contains settings specific to this Micra, and can "
                "be moved to another Tondo to restore settings.",
                detail.c_str(), detail.empty() ? "" : ".\n");
  lv_obj_t* card = open_modal("Settings backed up", body);
  modal_button(modal_button_row(card), "OK", ui::theme::rail(), on_backup_cancel, this);
  update_settings_view();  // the status line now has a backup to describe
}

void App::open_reset_stats_modal() {
  if (shots_ == nullptr || !shots_->available()) return;
  lv_obj_t* card = open_modal(
      "Reset stats?",
      "The headline stats restart from now. Recorded shots stay on the SD "
      "card untouched.\n(Undo: delete Tondo/stats_since.txt on a computer.)");
  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, ui::dp(10), 0);
  modal_button(row, "Reset", ui::theme::warn(), on_reset_stats_confirm, this);
  modal_button(row, "Cancel", ui::theme::rail(), on_reset_stats_cancel, this);
}

// Settings > Tondo > About > "Diagnostic log": the tail of the in-RAM log ring in a
// scrollable box that LIVE-TAILS — a 1s timer re-snapshots the ring, and the
// view stays pinned to the newest lines unless the user has scrolled up to
// read. (The full ring is at http://<ip>/log.)
void App::open_log_modal() {
  lv_obj_t* card = open_modal("Diagnostic log", "");
  lv_obj_set_width(card, lv_pct(94));  // log lines are wide; use the screen

  lv_obj_t* box = lv_obj_create(card);
  lv_obj_remove_style_all(box);
  lv_obj_set_width(box, lv_pct(100));
  lv_obj_set_height(box, ui::layout_height(screen_) * 58 / 100);
  lv_obj_set_style_bg_color(box, lv_color_hex(ui::theme::bg()), 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, ui::dp(6), 0);
  lv_obj_set_style_pad_all(box, ui::dp(8), 0);
  lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(box, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(box, LV_SCROLLBAR_MODE_AUTO);

  lv_obj_t* text = lv_label_create(box);
  lv_obj_set_width(text, lv_pct(100));
  lv_label_set_long_mode(text, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_color(text, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(text, ui::font_dp(12), 0);

  log_box_ = box;
  log_label_ = text;
  refresh_log_modal();  // paint now, not a timer period later
  log_timer_ = lv_timer_create(
      [](lv_timer_t* t) {
        static_cast<App*>(lv_timer_get_user_data(t))->refresh_log_modal();
      },
      1000, this);

  modal_button(card, "Close", ui::theme::rail(), on_log_modal_close, this);
}

void App::refresh_log_modal() {
  if (log_box_ == nullptr || log_label_ == nullptr) return;
  // A few KB is plenty for on-glass reading and keeps the label's layout
  // cost down; the label copies the text, so the staging buffer is transient.
  constexpr size_t kTailBytes = 4 * 1024;
  char* tail = static_cast<char*>(lv_malloc(kTailBytes));
  if (tail == nullptr) return;
  const size_t n = core::log_ring().snapshot_tail(tail, kTailBytes);
  // Follow the tail only while the user is already at (or near) the bottom —
  // scrolling up to read pauses the auto-scroll until they return.
  const bool follow = lv_obj_get_scroll_bottom(log_box_) <= ui::dp(12);
  ui::set_text(log_label_, n > 0 ? tail : "(log is empty)");  // no-op if unchanged
  lv_free(tail);
  if (follow) {
    lv_obj_update_layout(log_box_);
    lv_obj_scroll_to_y(log_box_, LV_COORD_MAX, LV_ANIM_OFF);
  }
}

void App::confirm_reset_stats() {
  if (shots_ != nullptr && clock_ != nullptr) {
    const int64_t now = clock_->now_unix();
    if (now != 0) shots_->set_stats_since(now);
  }
  close_modal();
  hist_built_count_ = -1;  // repaint metrics + caption on the next pass
  update_history_view();
}

void App::open_shot_card(uint32_t id) {
  if (shots_ == nullptr || shot_view_ == nullptr ||
      !shots_->read(id, *shot_view_)) return;
  close_modal();
  // Near-full-screen overlay; tap anywhere outside (or on the header) closes.
  lv_obj_t* bg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_70, 0);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(bg, on_shot_modal_close, LV_EVENT_CLICKED, this);
  fit_overlay_to_glass(bg, screen_);
  modal_ = bg;
  if (tabview_ != nullptr) lv_obj_add_flag(tabview_, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t* holder = lv_obj_create(bg);
  lv_obj_remove_style_all(holder);
  lv_obj_add_flag(holder, LV_OBJ_FLAG_EVENT_BUBBLE);  // card taps bubble to bg
  lv_obj_set_size(holder, lv_pct(96), lv_pct(94));
  lv_obj_center(holder);
  lv_obj_t* delete_btn = nullptr;
  ui::build_shot_card(holder, *shot_view_, screen_,
                      clock_ != nullptr && clock_->use_24h(), &delete_btn);
  pending_delete_id_ = id;
  if (delete_btn != nullptr)
    lv_obj_add_event_cb(delete_btn, on_shot_delete, LV_EVENT_CLICKED, this);
}

void App::open_delete_shot_modal() {
  if (shots_ == nullptr) return;
  // open_modal closes the shot-card modal; pending_delete_id_ carries the id.
  lv_obj_t* card = open_modal(
      "Delete this shot?",
      "Removes it from the SD card. The headline stats recalculate without "
      "it. This can't be undone.");
  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, ui::dp(10), 0);
  modal_button(row, "Delete", ui::theme::alert(), on_delete_shot_confirm, this);
  modal_button(row, "Cancel", ui::theme::rail(), on_delete_shot_cancel, this);
}

void App::confirm_delete_shot() {
  if (shots_ != nullptr && pending_delete_id_ != 0)
    shots_->remove(pending_delete_id_);
  pending_delete_id_ = 0;
  close_modal();
  hist_built_count_ = -1;  // rebuild the list + metrics on the next pass
  update_history_view();
}

void App::zoom_step(int dir) {
  int i = stats_.zoom_idx + dir;
  if (i < 0) i = 0;
  if (i >= kZoomCount) i = kZoomCount - 1;  // clamp (no wrap)
  stats_.zoom_idx = i;
  update_stats_view();
}

void App::set_low_battery_handler(float cutoff_volts, std::function<void()> on_critical) {
  batt_cutoff_volts_ = cutoff_volts;
  batt_low_handler_ = std::move(on_critical);
}

void App::update_battery_runtime(const core::BatteryState& b) {
  const uint32_t now = lv_tick_get();

  // --- Ring maintenance (every refresh, to catch the minute boundary) ---
  if (!b.present) {
    batt_hist_count_ = 0;  // USB power / no battery -> no window
    batt_hist_head_ = 0;
    batt_last_sample_ms_ = 0;
  } else if (batt_hist_count_ == 0 || now - batt_last_sample_ms_ >= 60000u) {
    batt_hist_[batt_hist_head_] = {now, b.percent};  // one sample / minute
    batt_hist_head_ = (batt_hist_head_ + 1) % kBattHist;
    if (batt_hist_count_ < kBattHist) ++batt_hist_count_;
    batt_last_sample_ms_ = now;
  }

  // --- Recompute the displayed estimate at most every 5 s (no need to churn it
  //     every 500 ms; the rate comes from ring samples that change once a min). ---
  if (batt_runtime_calc_ms_ != 0 && now - batt_runtime_calc_ms_ < 5000u) return;
  batt_runtime_calc_ms_ = now;

  char* rt = batt_runtime_text_;
  const size_t n = sizeof(batt_runtime_text_);
  if (!b.present) {
    std::snprintf(rt, n, b.usb ? "USB power" : "-");
  } else if (batt_hist_count_ < 2) {
    std::snprintf(rt, n, "Estimating...");
  } else {
    // Rate from ring samples only (oldest vs newest) — a ~10-min average.
    const int oldest = (batt_hist_head_ - batt_hist_count_ + 2 * kBattHist) % kBattHist;
    const int newest = (batt_hist_head_ - 1 + kBattHist) % kBattHist;
    const uint32_t span = batt_hist_[newest].t_ms - batt_hist_[oldest].t_ms;
    const int drop = batt_hist_[oldest].pct - batt_hist_[newest].pct;
    const int cur = batt_hist_[newest].pct;
    if (span < 3u * 60 * 1000) {
      std::snprintf(rt, n, "Estimating...");
    } else if (drop <= 0) {
      std::snprintf(rt, n, ">24h");  // not dropping -> effectively infinite
    } else {
      const uint64_t rem_min =
          static_cast<uint64_t>(cur) * span / (static_cast<uint32_t>(drop) * 60000u);
      if (rem_min >= 24 * 60)
        std::snprintf(rt, n, ">24h");
      else if (rem_min >= 60)
        std::snprintf(rt, n, "%uh %um", static_cast<unsigned>(rem_min / 60),
                      static_cast<unsigned>(rem_min % 60));
      else
        std::snprintf(rt, n, "%um", static_cast<unsigned>(rem_min));
    }
  }
}

// Settings > Tondo > About: this remote's firmware and vitals, then the
// machine's Device Information fields. Refreshed while the page is showing
// (Uptime ticks), and on entry.
void App::update_about_view() {
  if (settings_.device_about_page == nullptr || settings_.menu == nullptr ||
      lv_menu_get_cur_main_page(settings_.menu) != settings_.device_about_page)
    return;
  const core::MachineSnapshot snap =
      (machine_ != nullptr) ? machine_->snapshot() : core::MachineSnapshot{};
  // Row 0 is THIS remote's firmware; the rest are the machine's Device
  // Information Service fields (read on connect; "-" until populated).
  char rfw[40];
  if (fw::kGitRev[0] != '\0')
    std::snprintf(rfw, sizeof(rfw), "v%s (%s)", fw::kVersion, fw::kGitRev);
  else
    std::snprintf(rfw, sizeof(rfw), "v%s", fw::kVersion);

  // Battery runtime is computed (throttled, ~10-min average) in
  // update_battery_runtime; just display the cached string here.
  // Uptime is time-since-boot off the LVGL tick (wraps at ~49 days).
  char up[20];
  const uint32_t up_s = lv_tick_get() / 1000u;
  if (up_s >= 86400u)
    std::snprintf(up, sizeof(up), "%ud %uh", static_cast<unsigned>(up_s / 86400u),
                  static_cast<unsigned>(up_s % 86400u / 3600u));
  else if (up_s >= 3600u)
    std::snprintf(up, sizeof(up), "%uh %um", static_cast<unsigned>(up_s / 3600u),
                  static_cast<unsigned>(up_s % 3600u / 60u));
  else if (up_s >= 60u)
    std::snprintf(up, sizeof(up), "%um %us", static_cast<unsigned>(up_s / 60u),
                  static_cast<unsigned>(up_s % 60u));
  else
    std::snprintf(up, sizeof(up), "%us", static_cast<unsigned>(up_s));

  // IP only means anything while the station is actually connected.
  const char* ip = (network_ != nullptr &&
                    network_->status() == core::NetState::Connected)
                       ? network_->ip()
                       : "";
  // NTP: honest "last real sync" (the RTC-provided boot time doesn't count).
  char ntp[24];
  const int nsec = (network_ != nullptr) ? network_->ntp_seconds_since_sync() : -1;
  if (nsec < 0)
    std::snprintf(ntp, sizeof(ntp), "not since boot");
  else if (nsec < 60)
    std::snprintf(ntp, sizeof(ntp), "%ds ago", nsec);
  else if (nsec < 3600)
    std::snprintf(ntp, sizeof(ntp), "%dm ago", nsec / 60);
  else
    std::snprintf(ntp, sizeof(ntp), "%dh ago", nsec / 3600);

  const char* vals[kAboutRows] = {rfw,
                                      batt_runtime_text_,
                                      up,
                                      ip,
                                      ntp,
                                      snap.manufacturer,
                                      snap.model,
                                      snap.serial,
                                      snap.firmware,
                                      snap.software};
  for (int i = 0; i < kAboutRows; ++i) {
    if (settings_.about_val[i] == nullptr) continue;
    const bool have = vals[i] != nullptr && vals[i][0] != '\0';
    ui::set_text(settings_.about_val[i], have ? vals[i] : "-");
  }
}

void App::update_stats_view() {
  if (history_ == nullptr || stats_.chart == nullptr) return;

  const core::MachineSnapshot snap =
      (machine_ != nullptr) ? machine_->snapshot() : core::MachineSnapshot{};
  const bool connected = snap.link == core::Link::Connected;


  if (stats_.active == kStatsHistory) {
    update_history_view();
    return;
  }

  const ZoomLevel& z = kZooms[stats_.zoom_idx];
  stats_.window_s = z.window_s;
  // Grey the zoom buttons at the ends of the window range (+ = shorter window).
  set_clickable(stats_.zoom_in, stats_.zoom_idx > 0);
  set_clickable(stats_.zoom_out, stats_.zoom_idx < kZoomCount - 1);
  // Tight ranges (start near ambient, not 0) so the curve fills the plot and the
  // 5 drawn Y labels land on round numbers: brew 20/40/60/80/100, steam
  // 20/50/80/110/140.
  stats_.y_min = 20;
  stats_.y_max = (stats_.active == kStatsBoiler) ? 140 : 100;
  stats_.fahrenheit = display_->use_fahrenheit();  // chart stays C; labels convert
  // The chart holds degrees x value_scale (tenths on round glass, whose axis
  // fits the data closely; whole degrees elsewhere).
  const int vscale = stats_.value_scale > 0 ? stats_.value_scale : 1;
  lv_chart_set_range(stats_.chart, LV_CHART_AXIS_PRIMARY_Y, stats_.y_min * vscale,
                     stats_.y_max * vscale);

  // Set-point reference line: the current target for this boiler (none when
  // disconnected, or for the steam boiler while steam is off).
  if (!connected || (stats_.active == kStatsBoiler && !snap.steam_enabled)) {
    stats_.target = NAN;
  } else {
    stats_.target = (stats_.active == kStatsBoiler) ? snap.boiler_target_c : snap.brew_target_c;
  }

  // Size the chart to ~one bucket per 2 sample intervals so a bucket reliably
  // holds a sample — no sparsity gaps (hence no interpolation, which warped the
  // line as samples shifted buckets). Empty buckets are then real disconnects.
  const uint32_t interval = history_->sample_interval_s();
  int n = (interval > 0) ? static_cast<int>(z.window_s / (interval * 2)) : kStatsPoints;
  if (n < 8) n = 8;
  if (n > kStatsPoints) n = kStatsPoints;
  if (static_cast<int>(lv_chart_get_point_count(stats_.chart)) != n)
    lv_chart_set_point_count(stats_.chart, n);

  float brew[kStatsPoints];
  float boiler[kStatsPoints];
  history_->series(z.window_s, brew, boiler, n);
  const float* data = (stats_.active == kStatsBoiler) ? boiler : brew;

  bool any = false;
  for (int i = 0; i < n; ++i) {
    if (std::isnan(data[i])) {
      lv_chart_set_value_by_id(stats_.chart, stats_.series, i, LV_CHART_POINT_NONE);
    } else {
      lv_chart_set_value_by_id(stats_.chart, stats_.series, i,
                               static_cast<int32_t>(std::lroundf(data[i] * vscale)));
      any = true;
    }
  }
  if (stats_.empty_label != nullptr) {
    if (any) lv_obj_add_flag(stats_.empty_label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(stats_.empty_label, LV_OBJ_FLAG_HIDDEN);
  }
  lv_chart_refresh(stats_.chart);
  lv_obj_invalidate(stats_.chart);  // redraw the overlay (axes, set-point, gaps)
  ui::stats_round_refresh(stats_);  // round glass: latest reading + window label
}

void App::update_settings_view() {
  update_scale_view();  // refresh the Scale page (independent change-detection)
  update_about_view();  // ...and About, while it is the page showing

  // Backflush needs the drive line: grey the entry when the harness setting is
  // off (the screen itself explains why if they get there another way).
  if (settings_.backflush_btn != nullptr && brew_ != nullptr)
    set_clickable(settings_.backflush_btn, brew_->snapshot().relay);

  // WiFi status line (Device page): reflect the live connection state.
  if (network_ != nullptr && settings_.wifi_status != nullptr) {
    // The enable switch can change behind the UI's back: the setup portal
    // turns WiFi on when credentials are saved. Sync it here (guarded — a
    // programmatic state change fires no VALUE_CHANGED, so no feedback loop).
    if (settings_.wifi_switch != nullptr) {
      const bool en = network_->enabled();
      if (en != lv_obj_has_state(settings_.wifi_switch, LV_STATE_CHECKED)) {
        if (en) lv_obj_add_state(settings_.wifi_switch, LV_STATE_CHECKED);
        else lv_obj_remove_state(settings_.wifi_switch, LV_STATE_CHECKED);
      }
    }
    char buf[64];
    uint32_t color = ui::theme::muted();
    switch (network_->status()) {
      case core::NetState::Disabled:
        std::snprintf(buf, sizeof(buf), "Off");
        break;
      case core::NetState::Connecting:
        std::snprintf(buf, sizeof(buf), "Connecting" LV_SYMBOL_WIFI);
        break;
      case core::NetState::Connected:
        std::snprintf(buf, sizeof(buf), "%s  %s", network_->ssid(), network_->ip());
        color = ui::theme::ok();
        break;
      case core::NetState::Failed:
        std::snprintf(buf, sizeof(buf), "Connection failed");
        color = ui::theme::alert();
        break;
    }
    ui::set_text(settings_.wifi_status, buf);
    ui::set_text_color(settings_.wifi_status, color);

    // The phone page: reachable at <name>.local while WiFi is connected.
    if (settings_.web_address != nullptr) {
      const bool up = network_->status() == core::NetState::Connected;
      if (up) std::snprintf(buf, sizeof(buf), "%s.local", network_->web_name());
      else std::snprintf(buf, sizeof(buf), "Needs WiFi");
      ui::set_text(settings_.web_address, buf);
      ui::set_text_color(settings_.web_address,
                         up ? ui::theme::text() : ui::theme::muted());
      ui::set_text(settings_.web_pin, network_->web_pin()[0] ? network_->web_pin() : "----");
    }
  }

  // Grinder page: the address to type into the grinder, and whether one is
  // polling (every 2 s while it is).
  if (settings_.grinder_address != nullptr) {
    char buf[64];
    const bool up = network_ != nullptr && network_->status() == core::NetState::Connected;
    if (up) std::snprintf(buf, sizeof(buf), "%s", network_->ip());
    else std::snprintf(buf, sizeof(buf), "Needs WiFi");
    ui::set_text(settings_.grinder_address, buf);
    ui::set_text_color(settings_.grinder_address, up ? ui::theme::text() : ui::theme::muted());
    const bool heard = grinder_on_ && grinder_heard_ &&
                       lv_tick_elaps(grinder_heard_ms_) < kGrinderQuietMs;
    const char* st = !grinder_on_ ? "Off" : heard ? "Connected" : "Waiting for the grinder";
    ui::set_text(settings_.grinder_status, st);
    ui::set_text_color(settings_.grinder_status, heard ? ui::theme::ok() : ui::theme::muted());
  }

  // Backup page: say what is actually on the card, and grey Restore when there
  // is nothing to restore (or the backup outranks this firmware).
  if (backup_ != nullptr && settings_.backup_status != nullptr) {
    const core::BackupInfo info = backup_->info();
    char buf[128];
    uint32_t color = ui::theme::muted();
    if (!info.medium_ready) {
      std::snprintf(buf, sizeof(buf), "No card inserted");
    } else if (!info.file_present) {
      std::snprintf(buf, sizeof(buf), "No settings backup on this card");
    } else {
      char stamp[32];
      format_stamp(stamp, sizeof(stamp), info.saved_unix);
      const char* holds = info.has_wifi && info.has_token ? "WiFi and pairing token"
                          : info.has_wifi                  ? "WiFi, no pairing token"
                          : info.has_token                 ? "pairing token, no WiFi"
                                                           : "no WiFi or pairing token";
      std::snprintf(buf, sizeof(buf), "%s  (firmware %s)\n%s\nIncludes %s", stamp,
                    info.version.c_str(), info.board.c_str(), holds);
      color = ui::theme::ok();
    }
    ui::set_text(settings_.backup_status, buf);
    ui::set_text_color(settings_.backup_status, color);
    set_clickable(settings_.backup_btn, info.medium_ready);
    set_clickable(settings_.restore_btn,
                  info.medium_ready && info.file_present && !info.newer_firmware);
  }

  if (provisioner_ == nullptr) return;

  // Saved-machine row: name + Forget, plus one of: Setup (no token yet) or
  // Connect/Disconnect (tokened) in the same slot.
  const std::string saved = provisioner_->saved_name();
  if (saved.empty()) {
    lv_obj_add_flag(settings_.saved_row, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(settings_.saved_row, LV_OBJ_FLAG_HIDDEN);
    ui::set_text(settings_.saved_label, saved.c_str());
    const bool tokened = provisioner_->has_token();
    if (tokened) {
      lv_obj_add_flag(settings_.setup_btn, LV_OBJ_FLAG_HIDDEN);
      lv_obj_remove_flag(settings_.connect_btn, LV_OBJ_FLAG_HIDDEN);
      const bool on = provisioner_->connect_enabled();
      ui::set_text(settings_.connect_label, on ? "Disconnect" : "Connect");
      ui::set_bg_color(settings_.connect_btn,
                       on ? ui::theme::rail() : ui::theme::accent());
    } else {
      lv_obj_remove_flag(settings_.setup_btn, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(settings_.connect_btn, LV_OBJ_FLAG_HIDDEN);
    }
  }


  const bool scanning = provisioner_->scanning();
  const std::vector<core::ScanResult> results = provisioner_->scan_results();
  const int count = static_cast<int>(results.size());
  if (settings_.last_scanning && !scanning) settings_.scan_done = true;

  if (scanning) {
    ui::set_text(settings_.status, "Scanning...");
  } else if (count == 0) {
    // A finished-but-empty scan needs to say so — silently reverting to the
    // idle hint reads as "the scan never ran" (user-reported while the scale
    // link had the radio; the scan preempts it now, but the answer can still
    // honestly be "nothing found").
    ui::set_text(settings_.status, settings_.scan_done
                                       ? "No machines found - power it on nearby, "
                                         "then Scan again"
                                       : "Tap Scan to find your machine");
  } else {
    ui::set_text(settings_.status, "Tap a machine to save it");
  }

  // Only rebuild the row list when results actually change (avoids flicker).
  if (count == settings_.last_count && scanning == settings_.last_scanning) return;
  settings_.last_count = count;
  settings_.last_scanning = scanning;

  lv_obj_clean(settings_.list);
  for (int i = 0; i < count; ++i) {
    lv_obj_t* row = ui::make_button(settings_.list);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_style_bg_color(row, lv_color_hex(ui::theme::card()), 0);
    lv_obj_add_event_cb(row, on_result_clicked, LV_EVENT_CLICKED, this);

    lv_obj_t* lbl = lv_label_create(row);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%s   %d dBm", results[i].name, results[i].rssi);
    lv_label_set_text(lbl, buf);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ui::theme::text()), 0);
    lv_obj_set_style_text_font(lbl, ui::font_dp(14), 0);
    lv_obj_center(lbl);
  }
}

// --- Scale settings (Scale page: connection + target weight) ----------------

namespace {
void set_target_label(ui::SettingsWidgets& s) {
  if (s.target_value == nullptr) return;
  char b[16];
  std::snprintf(b, sizeof(b), "%.0f g", static_cast<double>(s.target_g));
  lv_label_set_text(s.target_value, b);
}
void set_review_label(ui::SettingsWidgets& s) {
  if (s.review_value == nullptr) return;
  char b[16];
  std::snprintf(b, sizeof(b), "%d s", s.review_hold_s);
  lv_label_set_text(s.review_value, b);
}
void set_lead_in_label(ui::SettingsWidgets& s) {
  if (s.lead_value == nullptr) return;
  char b[16];
  std::snprintf(b, sizeof(b), "%d s", s.detect_lead_in_s);
  lv_label_set_text(s.lead_value, b);
}
}  // namespace

void App::update_scale_view() {
  if (scale_provisioner_ == nullptr) return;

  // Saved-scale row: name + Connect/Disconnect + Forget (no token for scales).
  const std::string saved = scale_provisioner_->saved_name();
  if (saved.empty()) {
    lv_obj_add_flag(settings_.scale_saved_row, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(settings_.scale_saved_row, LV_OBJ_FLAG_HIDDEN);
    ui::set_text(settings_.scale_saved_label, saved.c_str());
    lv_obj_remove_flag(settings_.scale_connect_btn, LV_OBJ_FLAG_HIDDEN);
    const bool on = scale_provisioner_->connect_enabled();
    ui::set_text(settings_.scale_connect_label, on ? "Disconnect" : "Connect");
    ui::set_bg_color(settings_.scale_connect_btn,
                     on ? ui::theme::rail() : ui::theme::accent());
  }

  // Scale > Device settings page: discoverable in every state.
  // Nothing saved -> pairing hint; saved but offline -> the model's rows,
  // disabled with "--", plus a Connect prompt; connected -> live values.
  // Recomputed from live state on every refresh (like the Home shot lockout),
  // so no path can leave a row stuck disabled or a stale value shown.
  if (settings_.scale_dev_hint != nullptr && scale_ != nullptr) {
    const auto show = [](lv_obj_t* obj, bool on) {
      if (on == lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) {
        if (on)
          lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
        else
          lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
      }
    };
    const bool have_scale = !saved.empty();
    const bool connected = scale_->snapshot().connected;
    const int count = have_scale ? scale_->device_setting_count() : 0;
    const bool shot = brew_ != nullptr && core::shot_in_flight(brew_->snapshot());
    show(settings_.scale_dev_hint, !have_scale);
    show(settings_.scale_dev_connect_row, have_scale && !connected);
    if (have_scale && !connected)
      ui::set_text(settings_.scale_dev_connect_label,
                   scale_provisioner_->connect_enabled() ? "Connecting..." : "Connect");
    for (int i = 0; i < core::kMaxScaleSettings; ++i) {
      const bool vis = i < count;
      show(settings_.scale_dev_rows[i], vis);
      if (!vis) continue;
      const core::ScaleSettingDesc d = scale_->device_setting(i);
      ui::set_text(settings_.scale_dev_labels[i], d.label);
      const int v = connected ? scale_->device_setting_value(i) : -1;
      ui::set_text(settings_.scale_dev_values[i],
                   (v >= 0 && v < d.option_count) ? d.option_labels[v] : "--");
      // Read-only rows (e.g. the Lunar's Mode) drop the button chrome
      // entirely — bare right-aligned text reads as information, while the
      // card-background chip is the affordance for "tap to change". USER_1
      // carries that look (built in settings_tab).
      if (d.read_only) {
        lv_obj_add_state(settings_.scale_dev_btns[i], LV_STATE_USER_1);
        lv_obj_remove_state(settings_.scale_dev_btns[i], LV_STATE_DISABLED);
        lv_obj_remove_flag(settings_.scale_dev_btns[i], LV_OBJ_FLAG_CLICKABLE);
      } else {
        lv_obj_remove_state(settings_.scale_dev_btns[i], LV_STATE_USER_1);
        lv_obj_add_flag(settings_.scale_dev_btns[i], LV_OBJ_FLAG_CLICKABLE);
        if (connected && !shot)
          lv_obj_remove_state(settings_.scale_dev_btns[i], LV_STATE_DISABLED);
        else
          lv_obj_add_state(settings_.scale_dev_btns[i], LV_STATE_DISABLED);
      }
    }
  }

  const bool scanning = scale_provisioner_->scanning();
  const std::vector<core::ScanResult> results = scale_provisioner_->scan_results();
  const int count = static_cast<int>(results.size());
  if (settings_.scale_last_scanning && !scanning) settings_.scale_scan_done = true;

  if (scanning) {
    ui::set_text(settings_.scale_status, "Scanning...");
  } else if (count == 0) {
    ui::set_text(settings_.scale_status, settings_.scale_scan_done
                                             ? "No scales found - wake the scale, "
                                               "then Scan again"
                                             : "Tap Scan to find your scale");
  } else {
    ui::set_text(settings_.scale_status, "Tap a scale to save it");
  }

  if (count == settings_.scale_last_count && scanning == settings_.scale_last_scanning)
    return;
  settings_.scale_last_count = count;
  settings_.scale_last_scanning = scanning;

  lv_obj_clean(settings_.scale_list);
  for (int i = 0; i < count; ++i) {
    lv_obj_t* row = ui::make_button(settings_.scale_list);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_style_bg_color(row, lv_color_hex(ui::theme::card()), 0);
    lv_obj_add_event_cb(row, on_scale_result_clicked, LV_EVENT_CLICKED, this);

    lv_obj_t* lbl = lv_label_create(row);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%s   %d dBm", results[i].name, results[i].rssi);
    lv_label_set_text(lbl, buf);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ui::theme::text()), 0);
    lv_obj_set_style_text_font(lbl, ui::font_dp(14), 0);
    lv_obj_center(lbl);
  }
  set_target_label(settings_);
  set_review_label(settings_);
  set_lead_in_label(settings_);
}

void App::start_scale_scan() {
  if (scale_provisioner_ == nullptr) return;
  scale_provisioner_->start_scan();
  settings_.scale_last_count = -1;  // force the list to rebuild next refresh
}

void App::save_scanned_scale(int index) {
  if (scale_provisioner_ == nullptr) return;
  const std::vector<core::ScanResult> results = scale_provisioner_->scan_results();
  if (index < 0 || index >= static_cast<int>(results.size())) return;
  scale_provisioner_->save_scale(results[index]);
  settings_.scale_last_count = -1;
  request_layout_rebuild(kSectionScaleBt);  // Home swaps to the scale-aware layout
}

void App::forget_scale() {
  if (scale_provisioner_ == nullptr) return;
  scale_provisioner_->forget();
  settings_.scale_last_count = -1;
  request_layout_rebuild(kSectionScaleBt);  // Home reverts to the classic layout
}

void App::toggle_scale_connection() {
  if (scale_provisioner_ == nullptr) return;
  // Same mid-shot refusal as tare_scale — also covers the Settings-tab
  // Connect/Disconnect button, which shares this path.
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) return;
  scale_provisioner_->set_connect_enabled(!scale_provisioner_->connect_enabled());
  update_scale_view();
}

void App::target_adjust(int dir) {
  settings_.target_g = clampf(settings_.target_g + dir, 5.0f, 120.0f);
  set_target_label(settings_);
  // Reflect on the Home scale panel immediately (don't wait for the next refresh).
  if (home_.scale_target != nullptr && home_.target_minus != nullptr) {
    char tb[16];
    std::snprintf(tb, sizeof(tb), "%.0f g", static_cast<double>(settings_.target_g));
    lv_label_set_text(home_.scale_target, tb);
  }
  if (brew_ != nullptr) brew_->set_target_weight_g(settings_.target_g);
}

void App::review_hold_adjust(int dir) {
  int v = settings_.review_hold_s + dir * 5;  // 5s steps
  if (v < 5) v = 5;
  if (v > 120) v = 120;
  settings_.review_hold_s = v;
  set_review_label(settings_);
  if (brew_ != nullptr) brew_->set_review_hold_s(v);
}

void App::detect_lead_in_adjust(int dir) {
  int v = settings_.detect_lead_in_s + dir;
  if (v < 0) v = 0;
  if (v > 10) v = 10;
  settings_.detect_lead_in_s = v;
  set_lead_in_label(settings_);
  if (brew_ != nullptr) brew_->set_detect_lead_in_s(v);
}


// ---- Round glass: temperature dial + steam sheet ---------------------------
// Both live on the top layer over a dimmed Home (the backdrop stays visible
// through the veil), in the same glass pieces as the Home. One at a time
// (dial_). They write through the same set-point paths as the Settings
// steppers (brew_dirty / boiler_dirty + the machine call), so Settings and
// Home agree and the machine's confirmation clears the edit as usual.

namespace {

void on_dial_close(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->close_dial();
}
void on_dial_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dial_step(-1);
}
void on_dial_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dial_step(+1);
}
void on_dial_arc(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dial_from_arc();
}
void on_dial_set(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->dial_commit();
}
void on_milk_drink(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_open_list(true);
}
void on_milk_type(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_open_list(false);
}
void on_milk_list_close(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_close_list();
}
template <int I>
void on_milk_pick(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_pick(I);
}
void on_milk_minus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_step_ml(-1);
}
void on_milk_plus(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_step_ml(+1);
}
void on_milk_tare(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->milk_tare();
}
template <int L>
void on_steam_level(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->steam_choose_level(L);
}
void on_steam_on(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->steam_choose_enabled(true);
}
void on_steam_off(lv_event_t* e) {
  static_cast<ui::App*>(lv_event_get_user_data(e))->steam_choose_enabled(false);
}

// The dimmed full-screen layer both sheets sit on (swallows stray taps).
lv_obj_t* make_sheet_layer(const ui::ScreenProfile& screen) {
  lv_obj_t* bg = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, screen.width, screen.height);
  lv_obj_set_style_bg_color(bg, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bg, 110, 0);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(bg, LV_OBJ_FLAG_SCROLLABLE);
  return bg;
}

lv_obj_t* make_sheet_label(lv_obj_t* parent, const lv_font_t* font, lv_opa_t opa) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_text_opa(l, opa, 0);
  return l;
}

// A glass button holding one centred label.
lv_obj_t* make_sheet_button(lv_obj_t* parent, int w, int h, ui::glass::Tone tone,
                            const char* text, const lv_font_t* font) {
  lv_obj_t* b = ui::glass::make_button(parent, LV_RADIUS_CIRCLE, tone);
  lv_obj_set_size(b, w, h);
  lv_obj_t* l = make_sheet_label(b, font, LV_OPA_COVER);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

}  // namespace

void App::close_dial() {
  if (dial_ == nullptr) return;
  // Async: this is usually called from a button INSIDE the sheet, mid-event.
  lv_obj_delete_async(dial_);
  dial_ = dial_value_ = dial_set_label_ = dial_arc_ = nullptr;
  for (lv_obj_t*& b : steam_btns_) b = nullptr;
  // The Milk sheet hands the scale back to the shot machinery.
  if (milk_arc_ != nullptr && brew_ != nullptr) brew_->set_scale_borrowed(false);
  milk_arc_ = milk_weight_ = milk_target_ = milk_status_ = nullptr;
  milk_drink_label_ = milk_type_label_ = milk_ml_label_ = nullptr;
  milk_list_ = nullptr;  // a child of dial_: gone with it
  // Bring Home back (open_* hid it so the sheet reads cleanly).
  if (tabview_ != nullptr && modal_ == nullptr)
    lv_obj_remove_flag(tabview_, LV_OBJ_FLAG_HIDDEN);
  if (home_.clock_label != nullptr)
    lv_obj_remove_flag(lv_obj_get_parent(home_.clock_label), LV_OBJ_FLAG_HIDDEN);
  sync_round_backdrop();
}

// A sheet replaces Home rather than layering over it: the clear glass would
// show every readout beneath. The backdrop stays; the arcs go too (the
// dial draws its own ring).
void App::hide_home_for_sheet() {
  if (tabview_ != nullptr) lv_obj_add_flag(tabview_, LV_OBJ_FLAG_HIDDEN);
  if (home_.rg_ring != nullptr) lv_obj_add_flag(home_.rg_ring, LV_OBJ_FLAG_HIDDEN);
  // The clock tray would sit on the dial's tick ring.
  if (home_.clock_label != nullptr)
    lv_obj_add_flag(lv_obj_get_parent(home_.clock_label), LV_OBJ_FLAG_HIDDEN);
}

void App::open_brew_dial() {
  close_dial();
  if (!ui::is_round(screen_)) return;
  const bool f = display_->use_fahrenheit();
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };
  dial_target_c_ = std::round(settings_.brew_target * 2.0f) / 2.0f;

  lv_obj_t* bg = make_sheet_layer(screen_);
  dial_ = bg;
  hide_home_for_sheet();

  // Tick ring: 80..100 C (or the same span in F) over the Home arcs' 300 deg.
  lv_obj_t* sc = lv_scale_create(bg);
  lv_obj_set_size(sc, at(760), at(760));
  lv_obj_center(sc);
  lv_scale_set_mode(sc, LV_SCALE_MODE_ROUND_INNER);
  lv_scale_set_angle_range(sc, 300);
  lv_scale_set_rotation(sc, 120);
  const int lo = static_cast<int>(std::lround(ui::temp_disp(core::kBrewTargetMinC, f)));
  const int hi = static_cast<int>(std::lround(ui::temp_disp(core::kBrewTargetMaxC, f)));
  lv_scale_set_range(sc, lo, hi);
  lv_scale_set_total_tick_count(sc, f ? static_cast<uint32_t>(hi - lo + 1) : 41u);
  lv_scale_set_major_tick_every(sc, f ? 9u : 10u);
  lv_scale_set_label_show(sc, true);
  lv_obj_set_style_arc_opa(sc, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_line_color(sc, lv_color_hex(0xFFFFFF), LV_PART_INDICATOR);
  lv_obj_set_style_line_width(sc, ui::dp(3), LV_PART_INDICATOR);
  lv_obj_set_style_length(sc, at(20), LV_PART_INDICATOR);
  lv_obj_set_style_text_color(sc, lv_color_hex(0xFFFFFF), LV_PART_INDICATOR);
  lv_obj_set_style_text_opa(sc, 190, LV_PART_INDICATOR);
  lv_obj_set_style_text_font(sc, ui::font_dp(16), LV_PART_INDICATOR);
  lv_obj_set_style_line_color(sc, lv_color_hex(0xFFFFFF), LV_PART_ITEMS);
  lv_obj_set_style_line_opa(sc, 90, LV_PART_ITEMS);
  lv_obj_set_style_line_width(sc, ui::dp(2), LV_PART_ITEMS);
  lv_obj_set_style_length(sc, at(12), LV_PART_ITEMS);
  lv_obj_remove_flag(sc, LV_OBJ_FLAG_CLICKABLE);

  // The dial itself: drag the glass knob round the ring (0.5 C steps).
  lv_obj_t* arc = lv_arc_create(bg);
  lv_obj_remove_style_all(arc);
  lv_obj_set_size(arc, 2 * (at(326) + at(6)), 2 * (at(326) + at(6)));
  lv_obj_center(arc);
  lv_arc_set_rotation(arc, 0);
  lv_arc_set_bg_angles(arc, 120, 60);
  lv_arc_set_range(arc, static_cast<int32_t>(core::kBrewTargetMinC * 2),
                   static_cast<int32_t>(core::kBrewTargetMaxC * 2));
  lv_arc_set_value(arc, static_cast<int32_t>(std::lround(dial_target_c_ * 2.0f)));
  lv_obj_set_style_arc_width(arc, at(12), LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, 36, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc, at(12), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, lv_color_hex(0xF2A24A), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(arc, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_bg_color(arc, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(arc, 95, LV_PART_KNOB);
  lv_obj_set_style_radius(arc, LV_RADIUS_CIRCLE, LV_PART_KNOB);
  lv_obj_set_style_pad_all(arc, at(22), LV_PART_KNOB);
  lv_obj_set_style_border_width(arc, ui::dp(2), LV_PART_KNOB);
  lv_obj_set_style_border_color(arc, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
  lv_obj_set_style_border_opa(arc, 200, LV_PART_KNOB);
  lv_obj_set_style_shadow_width(arc, ui::dp(24), LV_PART_KNOB);
  lv_obj_set_style_shadow_color(arc, lv_color_hex(0x000000), LV_PART_KNOB);
  lv_obj_set_style_shadow_opa(arc, 90, LV_PART_KNOB);
  lv_obj_add_flag(arc, LV_OBJ_FLAG_ADV_HITTEST);  // only the ring takes touches
  lv_obj_add_event_cb(arc, on_dial_arc, LV_EVENT_VALUE_CHANGED, this);
  dial_arc_ = arc;

  lv_obj_t* cap = make_sheet_label(bg, ui::font_dp(20), 225);
  lv_label_set_text(cap, "Brew temperature");
  lv_obj_align(cap, LV_ALIGN_TOP_MID, 0, at(196));
  dial_value_ = make_sheet_label(bg, &font_outfit_hero, LV_OPA_COVER);
  lv_obj_set_style_text_letter_space(dial_value_, -at(4), 0);
  lv_obj_align(dial_value_, LV_ALIGN_TOP_MID, 0, at(232));
  lv_obj_t* now = make_sheet_label(bg, ui::font_dp(16), 185);
  if (machine_ != nullptr && machine_->snapshot().link == core::Link::Connected) {
    // std::snprintf, not lv_label_set_text_fmt: LVGL's printf has no %f here.
    char t[32];
    std::snprintf(t, sizeof(t), "Boiler now %.1f°",
                  static_cast<double>(ui::temp_disp(machine_->snapshot().brew_temp_c, f)));
    lv_label_set_text(now, t);
  } else {
    lv_label_set_text(now, "Machine offline");
  }
  lv_obj_align(now, LV_ALIGN_TOP_MID, 0, at(366));

  lv_obj_t* minus = make_sheet_button(bg, at(76), at(76), ui::glass::Tone::kClear,
                                      ui::icon::kMinus, &font_lucide_28);
  lv_obj_align(minus, LV_ALIGN_TOP_MID, -at(112), at(420));
  lv_obj_add_event_cb(minus, on_dial_minus, LV_EVENT_CLICKED, this);
  lv_obj_t* plus = make_sheet_button(bg, at(76), at(76), ui::glass::Tone::kClear,
                                     ui::icon::kPlus, &font_lucide_28);
  lv_obj_align(plus, LV_ALIGN_TOP_MID, at(112), at(420));
  lv_obj_add_event_cb(plus, on_dial_plus, LV_EVENT_CLICKED, this);

  lv_obj_t* cancel = make_sheet_button(bg, at(72), at(72), ui::glass::Tone::kClear,
                                       ui::icon::kClose, &font_lucide_24);
  lv_obj_align(cancel, LV_ALIGN_TOP_MID, -at(112), at(540));
  lv_obj_add_event_cb(cancel, on_dial_close, LV_EVENT_CLICKED, this);
  lv_obj_t* set = make_sheet_button(bg, at(190), at(72), ui::glass::Tone::kBright, "",
                                    ui::font_dp(20));
  lv_obj_align(set, LV_ALIGN_TOP_MID, at(48), at(540));
  lv_obj_add_event_cb(set, on_dial_set, LV_EVENT_CLICKED, this);
  dial_set_label_ = lv_obj_get_child(set, -1);  // make_sheet_button's label (last child)
  dial_refresh_labels();
}

void App::dial_refresh_labels() {
  if (dial_value_ == nullptr) return;
  const bool f = display_->use_fahrenheit();
  const double v = static_cast<double>(ui::temp_disp(dial_target_c_, f));
  char t[24];
  std::snprintf(t, sizeof(t), "%.1f°", v);
  lv_label_set_text(dial_value_, t);
  if (dial_set_label_ != nullptr) {
    std::snprintf(t, sizeof(t), "Set %.1f°", v);
    lv_label_set_text(dial_set_label_, t);
  }
}

void App::dial_step(int half_degrees) {
  if (dial_arc_ == nullptr) return;
  dial_target_c_ = clampf(dial_target_c_ + 0.5f * static_cast<float>(half_degrees),
                          core::kBrewTargetMinC, core::kBrewTargetMaxC);
  lv_arc_set_value(dial_arc_, static_cast<int32_t>(std::lround(dial_target_c_ * 2.0f)));
  dial_refresh_labels();
}

void App::dial_from_arc() {
  if (dial_arc_ == nullptr) return;
  dial_target_c_ = static_cast<float>(lv_arc_get_value(dial_arc_)) / 2.0f;
  dial_refresh_labels();
}

void App::dial_commit() {
  // The absolute twin of brew_adjust: same dirty flag, labels and machine call.
  settings_.brew_target = clampf(dial_target_c_, core::kBrewTargetMinC, core::kBrewTargetMaxC);
  settings_.brew_dirty = true;
  set_brew_label(settings_, true, display_->use_fahrenheit());
  set_temp_controls_enabled(settings_, true);
  sync_home_setpoints(true);
  if (machine_ != nullptr) machine_->set_brew_target(settings_.brew_target);
  close_dial();
}

void App::open_steam_sheet() {
  close_dial();
  if (!ui::is_round(screen_)) return;
  const bool f = display_->use_fahrenheit();
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };

  lv_obj_t* bg = make_sheet_layer(screen_);
  dial_ = bg;
  hide_home_for_sheet();
  lv_obj_add_event_cb(bg, on_dial_close, LV_EVENT_CLICKED, this);  // tap outside: done

  lv_obj_t* card = ui::glass::make_panel(bg, at(44), ui::glass::Tone::kClear);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);  // swallow taps (not "outside")
  lv_obj_set_size(card, at(540), LV_SIZE_CONTENT);
  lv_obj_center(card);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(card, at(26), 0);
  lv_obj_set_style_pad_row(card, at(18), 0);

  lv_obj_t* title = make_sheet_label(card, ui::font_dp(24), LV_OPA_COVER);
  lv_label_set_text(title, "Steam boiler");

  auto row = [&](lv_obj_t* parent) {
    lv_obj_t* r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(r, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(r, at(12), 0);
    return r;
  };
  lv_obj_t* onoff = row(card);
  steam_btns_[0] = make_sheet_button(onoff, at(170), at(58), ui::glass::Tone::kClear, "On",
                                     ui::font_dp(20));
  lv_obj_add_event_cb(steam_btns_[0], on_steam_on, LV_EVENT_CLICKED, this);
  steam_btns_[1] = make_sheet_button(onoff, at(170), at(58), ui::glass::Tone::kClear, "Off",
                                     ui::font_dp(20));
  lv_obj_add_event_cb(steam_btns_[1], on_steam_off, LV_EVENT_CLICKED, this);

  lv_obj_t* levels = row(card);
  static constexpr lv_event_cb_t kLevelCb[3] = {on_steam_level<0>, on_steam_level<1>,
                                                on_steam_level<2>};
  for (int i = 0; i < 3; ++i) {
    char t[12];
    std::snprintf(t, sizeof(t), "%.0f°",
                  static_cast<double>(ui::temp_disp(core::kSteamLevelsC[i], f)));
    steam_btns_[2 + i] = make_sheet_button(levels, at(140), at(58), ui::glass::Tone::kClear, t,
                                           ui::font_dp(20));
    lv_obj_add_event_cb(steam_btns_[2 + i], kLevelCb[i], LV_EVENT_CLICKED, this);
  }

  lv_obj_t* done = make_sheet_button(card, at(200), at(58), ui::glass::Tone::kBright, "Done",
                                     ui::font_dp(20));
  lv_obj_add_event_cb(done, on_dial_close, LV_EVENT_CLICKED, this);
  steam_sheet_refresh();
}

void App::steam_sheet_refresh() {
  if (steam_btns_[0] == nullptr) return;
  using ui::glass::Tone;
  const bool on = settings_.steam_enabled;
  ui::glass::set_tone(steam_btns_[0], on ? Tone::kBright : Tone::kClear);
  ui::glass::set_tone(steam_btns_[1], on ? Tone::kClear : Tone::kBright);
  for (int i = 0; i < 3; ++i) {
    ui::glass::set_tone(steam_btns_[2 + i],
                        on && settings_.boiler_level == i ? Tone::kBright : Tone::kClear);
    if (on) lv_obj_remove_state(steam_btns_[2 + i], LV_STATE_DISABLED);
    else lv_obj_add_state(steam_btns_[2 + i], LV_STATE_DISABLED);
  }
}

void App::steam_choose_level(int level) {
  // The absolute twin of boiler_adjust.
  level = level < 0 ? 0 : (level > 2 ? 2 : level);
  settings_.boiler_level = level;
  settings_.boiler_dirty = true;
  set_boiler_label(settings_, true, display_->use_fahrenheit());
  set_temp_controls_enabled(settings_, true);
  sync_home_setpoints(true);
  if (machine_ != nullptr) machine_->set_steam_target(core::kSteamLevelsC[level]);
  steam_sheet_refresh();
}

void App::steam_choose_enabled(bool on) {
  steam_set_enabled(on);
  steam_sheet_refresh();
}

// ---- Milk sheet -------------------------------------------------------------
// Weigh milk into the steam pitcher for a drink. The drink sets a VOLUME of
// cold milk; the scale reads WEIGHT, so the target is that volume times the
// chosen milk's density (core/milk.h). A ring fills towards the target and
// turns green inside a small tolerance, amber past it.
//
// While it is open the scale is borrowed (IBrewController::set_scale_borrowed):
// a pour reads like a shot to the weight detector, and a pending auto-flush
// would rinse into the pitcher. So the sheet must not linger: it closes itself
// when a shot starts (the paddle still works) and after kMilkIdleMs without a
// change on the scale or a tap, and it holds the idle screen off until then.

namespace {
constexpr uint32_t kMilkInk = 0xF4ECE0;    // the ring while pouring: milk
constexpr uint32_t kMilkOver = 0xF2A24A;   // past the target: amber
constexpr uint32_t kMilkIdleMs = 5u * 60u * 1000u;
}  // namespace

void App::open_milk_sheet() {
  close_dial();
  if (!ui::is_round(screen_) || scale_ == nullptr || brew_ == nullptr) return;
  if (core::shot_in_flight(brew_->snapshot())) return;  // the shot owns the scale
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };
  milk_drink_ = core::milk_drink_index(display_->milk_drink());
  milk_type_ = core::milk_type_index(display_->milk_type());
  milk_ml_ = milk_ml_for(milk_drink_);

  lv_obj_t* bg = make_sheet_layer(screen_);
  dial_ = bg;
  hide_home_for_sheet();

  // The progress ring: the Home arcs' 300 deg, full at the target.
  lv_obj_t* arc = lv_arc_create(bg);
  lv_obj_remove_style_all(arc);
  lv_obj_set_size(arc, 2 * (at(326) + at(6)), 2 * (at(326) + at(6)));
  lv_obj_center(arc);
  lv_arc_set_rotation(arc, 0);
  lv_arc_set_bg_angles(arc, 120, 60);
  lv_arc_set_range(arc, 0, 1000);
  lv_arc_set_value(arc, 0);
  lv_obj_set_style_arc_width(arc, at(12), LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc, 36, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc, at(12), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, lv_color_hex(kMilkInk), LV_PART_INDICATOR);
  lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);  // a gauge, not a dial
  milk_arc_ = arc;

  milk_status_ = make_sheet_label(bg, ui::font_dp(20), 230);
  lv_obj_align(milk_status_, LV_ALIGN_TOP_MID, 0, at(150));
  milk_weight_ = make_sheet_label(bg, &font_outfit_hero, LV_OPA_COVER);
  lv_obj_set_style_text_letter_space(milk_weight_, -at(4), 0);
  lv_obj_align(milk_weight_, LV_ALIGN_TOP_MID, 0, at(184));
  milk_target_ = make_sheet_label(bg, ui::font_dp(20), 200);
  lv_obj_align(milk_target_, LV_ALIGN_TOP_MID, 0, at(334));

  auto row = [&](int y, int gap) {
    lv_obj_t* r = lv_obj_create(bg);
    lv_obj_remove_style_all(r);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(r, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(r, gap, 0);
    lv_obj_align(r, LV_ALIGN_TOP_MID, 0, y);
    return r;
  };
  // The drink and the milk: tap for the full list of each (milk_open_list).
  lv_obj_t* picks = row(at(382), at(14));
  lv_obj_t* drink = make_sheet_button(picks, at(214), at(56), ui::glass::Tone::kClear, "",
                                      ui::font_dp(20));
  milk_drink_label_ = lv_obj_get_child(drink, -1);
  lv_obj_add_event_cb(drink, on_milk_drink, LV_EVENT_CLICKED, this);
  lv_obj_t* type = make_sheet_button(picks, at(214), at(56), ui::glass::Tone::kClear, "",
                                     ui::font_dp(20));
  milk_type_label_ = lv_obj_get_child(type, -1);
  lv_obj_add_event_cb(type, on_milk_type, LV_EVENT_CLICKED, this);

  // The drink's amount, remembered per drink.
  lv_obj_t* vol = row(at(456), at(10));
  lv_obj_t* minus = make_sheet_button(vol, at(64), at(64), ui::glass::Tone::kClear,
                                      ui::icon::kMinus, &font_lucide_28);
  lv_obj_add_event_cb(minus, on_milk_minus, LV_EVENT_CLICKED, this);
  milk_ml_label_ = make_sheet_label(vol, ui::font_dp(28), LV_OPA_COVER);
  lv_obj_set_width(milk_ml_label_, at(150));
  lv_obj_set_style_text_align(milk_ml_label_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t* plus = make_sheet_button(vol, at(64), at(64), ui::glass::Tone::kClear,
                                     ui::icon::kPlus, &font_lucide_28);
  lv_obj_add_event_cb(plus, on_milk_plus, LV_EVENT_CLICKED, this);

  lv_obj_t* acts = row(at(546), at(24));
  lv_obj_t* tare = make_sheet_button(acts, at(150), at(64), ui::glass::Tone::kClear, "Tare",
                                     ui::font_dp(20));
  lv_obj_add_event_cb(tare, on_milk_tare, LV_EVENT_CLICKED, this);
  lv_obj_t* done = make_sheet_button(acts, at(150), at(64), ui::glass::Tone::kBright, "Done",
                                     ui::font_dp(20));
  lv_obj_add_event_cb(done, on_dial_close, LV_EVENT_CLICKED, this);

  brew_->set_scale_borrowed(true);
  milk_tared_ = false;
  milk_tone_ = -1;
  milk_last_g_ = scale_->snapshot().weight_g;
  milk_moved_ms_ = lv_tick_get();
  milk_refresh_labels();
}

void App::milk_refresh_labels() {
  if (milk_arc_ == nullptr) return;
  char t[48];
  // The chevron says "opens a list" (LV_SYMBOL_DOWN, from the Montserrat
  // fallback behind the round text font).
  std::snprintf(t, sizeof(t), "%s  " LV_SYMBOL_DOWN, core::kMilkDrinks[milk_drink_].name);
  lv_label_set_text(milk_drink_label_, t);
  std::snprintf(t, sizeof(t), "%s  " LV_SYMBOL_DOWN, core::kMilkTypes[milk_type_].name);
  lv_label_set_text(milk_type_label_, t);
  std::snprintf(t, sizeof(t), "%d ml", milk_ml_);
  lv_label_set_text(milk_ml_label_, t);
  std::snprintf(t, sizeof(t), "of %d g  \u00B7  %.3f g/ml",
                core::milk_target_g(milk_ml_, milk_type_),
                static_cast<double>(core::kMilkTypes[milk_type_].g_per_ml));
  lv_label_set_text(milk_target_, t);
  milk_seen_ = false;  // the target moved: redraw the ring and status
  milk_close_played_ = milk_target_played_ = milk_over_played_ = false;
  milk_tick();
}

void App::milk_tick() {
  if (milk_arc_ == nullptr || scale_ == nullptr) return;
  const core::ScaleSnapshot s = scale_->snapshot();
  // Called every loop from pump_scale_chart: only a new reading redraws.
  if (milk_seen_ && s.seq == milk_seq_ && s.connected == milk_connected_) return;
  milk_seen_ = true;
  milk_seq_ = s.seq;
  milk_connected_ = s.connected;
  const int target = core::milk_target_g(milk_ml_, milk_type_);
  const int tol = target * 3 / 100 > 3 ? target * 3 / 100 : 3;  // 3 %, at least 3 g
  char st[40];
  char wt[16];
  int permille = 0;
  int tone = 0;  // 0 pouring, 1 on target, 2 over, 3 no reading
  if (!s.connected) {
    tone = 3;
    std::snprintf(st, sizeof(st), "Scale off");
    std::snprintf(wt, sizeof(wt), "--");
  } else {
    if (std::fabs(s.weight_g - milk_last_g_) >= 2.0f) {
      milk_last_g_ = s.weight_g;
      milk_moved_ms_ = lv_tick_get();
    }
    const int g = static_cast<int>(std::lround(s.weight_g));
    permille = g <= 0 ? 0 : (g >= target ? 1000 : g * 1000 / target);
    std::snprintf(wt, sizeof(wt), "%d g", g);
    if (!milk_tared_) {
      std::snprintf(st, sizeof(st), "Pitcher on the scale, then Tare");
    } else if (g < -tol) {
      std::snprintf(st, sizeof(st), "Pitcher off? Tare again");
    } else if (g < target - tol) {
      std::snprintf(st, sizeof(st), "Pour %d g more", target - g);
    } else if (g > target + tol) {
      tone = 2;
      std::snprintf(st, sizeof(st), "%d g over", g - target);
    } else {
      tone = 1;
      std::snprintf(st, sizeof(st), "On target");
    }
  }
  ui::set_text(milk_weight_, wt);
  ui::set_text(milk_status_, st);
  // Heard as well as seen, once each per pour: a tick into the last fifth,
  // the target, and a warning past it.
  if (milk_tared_ && s.connected) {
    if (tone == 0 && permille >= 800 && !milk_close_played_) {
      milk_close_played_ = true;
      play_cue(core::Cue::MilkClose, 70);
    } else if (tone == 1 && !milk_target_played_) {
      milk_close_played_ = milk_target_played_ = true;
      play_cue(core::Cue::MilkOnTarget);
    } else if (tone == 2 && !milk_over_played_) {
      milk_close_played_ = milk_target_played_ = milk_over_played_ = true;
      play_cue(core::Cue::MilkOver);
    }
  }
  if (lv_arc_get_value(milk_arc_) != permille) lv_arc_set_value(milk_arc_, permille);
  if (tone != milk_tone_) {  // a style write redraws the whole ring: only on change
    milk_tone_ = tone;
    const uint32_t ink = tone == 1   ? ui::theme::ok()
                         : tone == 2 ? kMilkOver
                         : tone == 3 ? ui::theme::muted()
                                     : kMilkInk;
    lv_obj_set_style_arc_color(milk_arc_, lv_color_hex(ink), LV_PART_INDICATOR);
    lv_obj_set_style_text_color(milk_status_, lv_color_hex(tone == 0 ? 0xFFFFFF : ink), 0);
  }
}

// --- grinder link --------------------------------------------------------------
// The E64 WS's knob press after a grind (POST /api/v2/scripts/execute) lands
// here. On a real Xenia it starts the pump; here it only asks: the notice's
// Start shot is a touch at the machine (core/remote.h: NEVER A SHOT from the
// network). The grinder only learns from a shot it asked for, so the shot
// must begin AFTER the knob press: Start shot, or the paddle, both count.
namespace {
const char* grinder_reason_text(core::ShotStart r) {
  switch (r) {
    case core::ShotStart::kReady:    return nullptr;
    case core::ShotStart::kNoRelay:
      return "Start shot needs the wired paddle (Settings > Micra > Controls). "
             "Lift the paddle to start.";
    case core::ShotStart::kNotAuto:
      return "Start shot works in Auto shot. Lift the paddle to start, or set "
             "the shot pill to Auto shot.";
    case core::ShotStart::kNoScale:
      return "Start shot needs the scale, to stop at the weight. Connect it, "
             "or lift the paddle to start.";
    case core::ShotStart::kStandby:  return "The Micra is in standby. Turn it on first.";
    case core::ShotStart::kBusy:     return "Tondo is busy: wait for it to finish.";
    case core::ShotStart::kPaddleOn: return "The paddle is already up.";
  }
  return nullptr;
}
}  // namespace

void App::open_grinder_notice() {
  // Never over a cleaning lock or backflush cover (it would let touches
  // through them), or another notice the owner is in the middle of.
  if (clean_lock_overlay_ != nullptr || bf_overlay_ != nullptr) return;
  if (modal_ != nullptr && grinder_notice_ == nullptr) {
    show_toast("Grinder ready. Lift the paddle to start.");
    return;
  }
  lv_display_trigger_activity(nullptr);  // wake, as the ready alert does
  screensaver_tick();
  stop_ready_alert();
  close_dial();  // the dial / steam / Milk sheets (Milk lends the scale away)

  lv_obj_t* card = open_modal_card("Grinder ready");
  grinder_notice_ = modal_;
  grinder_notice_since_ = lv_tick_get();
  // A tap on the dimmed glass outside the card closes it.
  lv_obj_add_flag(modal_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(modal_, on_grinder_notice_bg, LV_EVENT_CLICKED, this);

  char head[64];
  const float target = brew_ != nullptr ? brew_->snapshot().target_weight_g : settings_.target_g;
  std::snprintf(head, sizeof(head), "Target %.0f g", static_cast<double>(target));
  lv_obj_t* t = lv_label_create(card);
  lv_label_set_text(t, head);
  lv_obj_set_style_text_color(t, lv_color_hex(ui::theme::text()), 0);
  lv_obj_set_style_text_font(t, ui::font_dp(36), 0);

  grinder_notice_text_ = lv_label_create(card);
  lv_obj_set_width(grinder_notice_text_, lv_pct(100));
  lv_label_set_long_mode(grinder_notice_text_, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(grinder_notice_text_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(grinder_notice_text_, lv_color_hex(ui::theme::muted()), 0);
  lv_obj_set_style_text_font(grinder_notice_text_, ui::font_dp(16), 0);
  lv_label_set_text(grinder_notice_text_, "");

  lv_obj_t* row = modal_button_row(card);
  lv_obj_t* later = modal_button(row, "Not now", ui::theme::rail(), on_grinder_not_now, this);
  grinder_start_btn_ =
      modal_button(row, "Start shot", ui::theme::accent(), on_grinder_start, this);
  if (row != card) {
    for (lv_obj_t* b : {later, grinder_start_btn_}) lv_obj_set_flex_grow(b, 1);
  }
  grinder_notice_reason_ = -1;
  grinder_notice_refresh();
}

void App::grinder_notice_refresh() {
  if (grinder_notice_ == nullptr || brew_ == nullptr) return;
  const core::ShotStart r = brew_->snapshot().shot_start;
  if (static_cast<int>(r) == grinder_notice_reason_) return;  // write on change only
  grinder_notice_reason_ = static_cast<int>(r);
  const char* why = grinder_reason_text(r);
  lv_label_set_text(grinder_notice_text_,
                    why != nullptr ? why
                                   : "Lock in the portafilter and start. Tondo stops "
                                     "the shot at the weight.");
  if (why == nullptr) lv_obj_remove_state(grinder_start_btn_, LV_STATE_DISABLED);
  else lv_obj_add_state(grinder_start_btn_, LV_STATE_DISABLED);
}

void App::grinder_notice_tap(lv_event_t* e) {
  // Only the overlay itself: a tap on the card or its buttons isn't "outside".
  if (lv_event_get_target(e) != lv_event_get_current_target(e)) return;
  close_modal();
}

void App::grinder_start_shot() {
  if (brew_ == nullptr || grinder_notice_ == nullptr) return;
  if (brew_->start_shot() != core::ShotStart::kReady) {
    grinder_notice_refresh();  // something changed under it: say what
    return;
  }
  close_modal();
  if (tabview_ != nullptr) lv_tabview_set_active(tabview_, 0, LV_ANIM_OFF);  // Home
  refresh();
}

void App::grinder_poll() {
  // A weight the grinder sent mid-shot becomes the target once the shot ends.
  if (grinder_pending_target_ > 0 && brew_ != nullptr &&
      !core::shot_in_flight(brew_->snapshot())) {
    if (grinder_on_ && grinder_target_on_ && grinder_pending_target_ != settings_.target_g) {
      settings_.target_g = grinder_pending_target_;
      target_adjust(0);
    }
    grinder_pending_target_ = 0;
  }
  // Is a grinder talking to us? (Settings > Tondo > Grinder > Status.)
  if (remote_ != nullptr) {
    const uint32_t polls = remote_->grinder_polls();
    if (polls != grinder_polls_seen_) {
      grinder_polls_seen_ = polls;
      grinder_heard_ms_ = lv_tick_get();
      grinder_heard_ = true;
    }
  }
  if (grinder_notice_ == nullptr) return;
  // The shot began (Start shot, or the paddle): the notice has done its job.
  // Left alone, it gives up after kGrinderNoticeMs.
  if ((brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) ||
      lv_tick_elaps(grinder_notice_since_) >= kGrinderNoticeMs) {
    close_modal();
    return;
  }
  grinder_notice_refresh();
}

void App::pose_grinder_notice(int weight_g) {
  grinder_on_ = true;
  if (weight_g > 0) {
    core::RemoteCmd c;
    c.kind = core::RemoteCmdKind::kGrinderRatio;
    c.value = static_cast<float>(weight_g);
    c.aux = 2;
    remote_apply(c);
  }
  open_grinder_notice();
}

void App::pose_settings_scroll_end() {
  if (settings_.menu == nullptr) return;
  lv_obj_t* page = lv_menu_get_cur_main_page(settings_.menu);
  if (page == nullptr) return;
  lv_obj_update_layout(page);
  lv_obj_scroll_to_y(page, LV_COORD_MAX, LV_ANIM_OFF);
}

void App::milk_poll() {
  if (milk_arc_ == nullptr) return;
  // A shot takes the scale back (the paddle runs one even with the sheet up).
  if (brew_ != nullptr && core::shot_in_flight(brew_->snapshot())) {
    close_dial();
    return;
  }
  if (lv_tick_elaps(milk_moved_ms_) >= kMilkIdleMs) {
    close_dial();
    return;
  }
  milk_tick();  // also catches a link that dropped without a new reading
}

int App::milk_ml_for(int drink) const {
  const int stored = display_->milk_ml(drink);
  return stored > 0 ? core::clamp_milk_ml(stored) : core::kMilkDrinks[drink].ml;
}

// The drink or milk capsule opens every choice at once, each with what it
// means (a drink's amount, a milk's density), the current one lit: tapping
// through them one at a time hid what the choices were (owner, 2026-10-31).
// An opaque veil over the sheet -- the clear glass rows would show the sheet
// through -- whose own tap (outside the card) closes it without a change.
void App::milk_open_list(bool drinks) {
  if (milk_arc_ == nullptr || dial_ == nullptr) return;
  milk_close_list();
  milk_moved_ms_ = lv_tick_get();
  milk_list_drinks_ = drinks;
  const int d = screen_.width < screen_.height ? screen_.width : screen_.height;
  auto at = [d](int px) { return px * d / 800; };

  lv_obj_t* veil = lv_obj_create(dial_);
  lv_obj_remove_style_all(veil);
  lv_obj_set_size(veil, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(veil, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(veil, LV_OPA_COVER, 0);
  lv_obj_add_flag(veil, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(veil, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(veil, on_milk_list_close, LV_EVENT_CLICKED, this);
  milk_list_ = veil;

  lv_obj_t* card = ui::glass::make_panel(veil, at(44), ui::glass::Tone::kClear);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);  // a tap between rows isn't "outside"
  lv_obj_set_size(card, at(460), LV_SIZE_CONTENT);
  lv_obj_center(card);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(card, at(22), 0);
  lv_obj_set_style_pad_row(card, at(10), 0);
  lv_obj_t* title = make_sheet_label(card, ui::font_dp(24), LV_OPA_COVER);
  lv_label_set_text(title, drinks ? "Drink" : "Milk");

  static constexpr lv_event_cb_t kPick[] = {on_milk_pick<0>, on_milk_pick<1>,
                                            on_milk_pick<2>, on_milk_pick<3>,
                                            on_milk_pick<4>, on_milk_pick<5>,
                                            on_milk_pick<6>, on_milk_pick<7>};
  static_assert(core::kMilkDrinkCount <= 8 && core::kMilkTypeCount <= 8,
                "one pick callback per row: add more to kPick");
  const int n = drinks ? core::kMilkDrinkCount : core::kMilkTypeCount;
  const int current = drinks ? milk_drink_ : milk_type_;
  for (int i = 0; i < n; ++i) {
    char t[48];
    if (drinks) {
      std::snprintf(t, sizeof(t), "%s  \u00B7  %d ml", core::kMilkDrinks[i].name,
                    milk_ml_for(i));
    } else {
      std::snprintf(t, sizeof(t), "%s  \u00B7  %.3f g/ml", core::kMilkTypes[i].name,
                    static_cast<double>(core::kMilkTypes[i].g_per_ml));
    }
    lv_obj_t* row = make_sheet_button(
        card, at(400), at(54), i == current ? ui::glass::Tone::kBright : ui::glass::Tone::kClear,
        t, ui::font_dp(20));
    lv_obj_add_event_cb(row, kPick[i], LV_EVENT_CLICKED, this);
  }
}

void App::milk_pick(int index) {
  if (milk_arc_ == nullptr) return;
  milk_moved_ms_ = lv_tick_get();
  if (milk_list_drinks_) {
    milk_drink_ = core::milk_drink_index(index);
    display_->set_milk_drink(milk_drink_);
    milk_ml_ = milk_ml_for(milk_drink_);
  } else {
    milk_type_ = core::milk_type_index(index);
    display_->set_milk_type(milk_type_);
  }
  milk_close_list();
  milk_refresh_labels();
}

void App::milk_close_list() {
  if (milk_list_ == nullptr) return;
  milk_moved_ms_ = lv_tick_get();
  // Async: called from a row (or the veil) inside the list, mid-event.
  lv_obj_delete_async(milk_list_);
  milk_list_ = nullptr;
}

void App::milk_step_ml(int dir) {
  if (milk_arc_ == nullptr) return;
  milk_moved_ms_ = lv_tick_get();
  const int ml = core::clamp_milk_ml(milk_ml_ + dir * core::kMilkMlStep);
  if (ml == milk_ml_) return;
  milk_ml_ = ml;
  // Back at the preset stores "preset" (0), so the drink follows the table.
  display_->set_milk_ml(milk_drink_, ml == core::kMilkDrinks[milk_drink_].ml ? 0 : ml);
  milk_refresh_labels();
}

void App::milk_tare() {
  if (milk_arc_ == nullptr || scale_ == nullptr) return;
  milk_moved_ms_ = lv_tick_get();
  scale_->tare();
  milk_tared_ = true;
  milk_close_played_ = milk_target_played_ = milk_over_played_ = false;
  milk_seen_ = false;  // the status changes now; the weight follows the scale
  milk_tick();
}

}  // namespace ui
