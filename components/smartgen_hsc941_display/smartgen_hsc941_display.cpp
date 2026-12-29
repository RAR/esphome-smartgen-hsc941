#include "smartgen_hsc941_display.h"
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace esphome {
namespace smartgen_hsc941_display {

static const char *const TAG = "smartgen_hsc941_display";

// Palette (matches the web dashboard)
static const uint32_t COLOR_OK = 0x22c55e;
static const uint32_t COLOR_WARN = 0xf59e0b;
static const uint32_t COLOR_BAD = 0xef4444;
static const uint32_t COLOR_MUTED = 0x8b93b3;
static const uint32_t COLOR_UNLIT = 0x3a4060;  // a lamp with nothing to report
static const uint32_t COLOR_TEXT = 0xdee2ec;
static const uint32_t COLOR_PANEL = 0x1a1e2b;
static const uint32_t COLOR_BAR = 0x3b82f6;

static const char *const NO_VALUE = "--";

// True when the sensor exists and holds a real reading. The hub publishes NaN
// for the controller's "no data" sentinels, which would print as "nan" and is
// undefined behaviour when cast to int for an arc.
static inline bool has_value(sensor::Sensor *s) { return s != nullptr && s->has_state() && !std::isnan(s->state); }

// ============================================================
//  Change-only setters
//  LVGL invalidates (and redraws) a widget on every set call, even when the
//  value is the same. The UI refreshes once a second and most values don't
//  change between refreshes, so only touch a widget when something differs.
// ============================================================
static void set_text(lv_obj_t *label, const char *text) {
  if (strcmp(lv_label_get_text(label), text) != 0)
    lv_label_set_text(label, text);
}

static void set_textf(lv_obj_t *label, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void set_textf(lv_obj_t *label, const char *fmt, ...) {
  char buf[48];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  set_text(label, buf);
}

static void set_text_color(lv_obj_t *obj, lv_color_t color) {
  if (!lv_color_eq(lv_obj_get_style_text_color(obj, LV_PART_MAIN), color))
    lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
}

static void set_border_color(lv_obj_t *obj, lv_color_t color) {
  if (!lv_color_eq(lv_obj_get_style_border_color(obj, LV_PART_MAIN), color))
    lv_obj_set_style_border_color(obj, color, LV_PART_MAIN);
}

static void set_bg_color(lv_obj_t *obj, lv_color_t color) {
  if (!lv_color_eq(lv_obj_get_style_bg_color(obj, LV_PART_MAIN), color))
    lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
}

// The bars are a track panel with a fill panel inside; the fill's width is
// the reading as a percentage of the track.
static void set_bar(lv_obj_t *fill, float percent) {
  int32_t width = lv_pct((int32_t) lroundf(std::min(100.0f, std::max(0.0f, percent))));
  if (lv_obj_get_style_width(fill, LV_PART_MAIN) != width)
    lv_obj_set_width(fill, width);
}

static void set_hidden(lv_obj_t *obj, bool hidden) {
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) == hidden)
    return;
  if (hidden)
    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

// Dims a button that cannot be used right now. It stays touchable on purpose:
// a tap then says why it is unavailable (see command_button_cb).
static void set_enabled(lv_obj_t *btn, bool enabled) {
  lv_opa_t opa = enabled ? LV_OPA_COVER : LV_OPA_40;
  if (lv_obj_get_style_opa(btn, LV_PART_MAIN) != opa)
    lv_obj_set_style_opa(btn, opa, LV_PART_MAIN);
}

// Steady highlight for the button matching the controller's current state. A
// static outline (rather than a looping animation) lets the screen go idle.
static void set_btn_active(lv_obj_t *btn, bool active, uint32_t color) {
  int32_t width = active ? 3 : 0;
  if (lv_obj_get_style_outline_width(btn, LV_PART_MAIN) == width)
    return;
  if (active) {
    lv_obj_set_style_outline_color(btn, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_outline_pad(btn, 2, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(btn, LV_OPA_COVER, LV_PART_MAIN);
  }
  lv_obj_set_style_outline_width(btn, width, LV_PART_MAIN);
}

// 0 = normal (the colour the widget was built with), 1 = caution, 2 = out of range
static lv_color_t level_color(int level, lv_color_t normal) {
  if (level >= 2)
    return lv_color_hex(COLOR_BAD);
  if (level == 1)
    return lv_color_hex(COLOR_WARN);
  return normal;
}

// Pulse the header badge border while a shutdown alarm is active — the one
// animation kept, because it is the one state that should draw the eye.
static void alarm_pulse_cb(void *obj, int32_t v) {
  lv_obj_set_style_border_opa((lv_obj_t *) obj, (lv_opa_t) v, LV_PART_MAIN);
}

static void set_alarm_pulse(lv_obj_t *obj, bool on) {
  bool running = lv_anim_get(obj, alarm_pulse_cb) != nullptr;
  if (on && !running) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, LV_OPA_30, LV_OPA_COVER);
    lv_anim_set_duration(&a, 600);
    lv_anim_set_reverse_duration(&a, 600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a, alarm_pulse_cb);
    lv_anim_start(&a);
  } else if (!on && running) {
    lv_anim_delete(obj, alarm_pulse_cb);
    lv_obj_set_style_border_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
  }
}

// Create a full-width list row with the shared background style.
static lv_obj_t *add_list_item(lv_obj_t *list, const char *text) {
  lv_obj_t *item = lv_label_create(list);
  lv_label_set_text(item, text);
  lv_obj_set_width(item, LV_PCT(100));
  lv_obj_set_style_bg_color(item, lv_color_hex(COLOR_PANEL), 0);
  lv_obj_set_style_bg_opa(item, LV_OPA_COVER, 0);
  return item;
}

// ============================================================
//  Toast — short message at the bottom of the screen
// ============================================================
static lv_obj_t *s_toast = nullptr;
static uint32_t s_toast_until_ms = 0;
static bool s_toast_sticky = false;
static const uint32_t TOAST_MS = 3500;
static const uint32_t TOAST_LONG_MS = 7000;  // failures stay up long enough to be read
static const uint32_t TOAST_STICKY = 0;      // stays until the next toast replaces it

static const uint32_t TOAST_NEUTRAL = 0x374151;
static const uint32_t TOAST_GOOD = 0x15803d;
static const uint32_t TOAST_ERROR = 0xb91c1c;

static void toast(const char *text, uint32_t color, uint32_t duration_ms = TOAST_MS) {
  if (s_toast == nullptr) {
    s_toast = lv_label_create(lv_layer_top());
    lv_obj_set_style_text_font(s_toast, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(s_toast, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_bg_opa(s_toast, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_toast, 8, 0);
    lv_obj_set_style_pad_hor(s_toast, 24, 0);
    lv_obj_set_style_pad_ver(s_toast, 12, 0);
    lv_obj_set_style_max_width(s_toast, 900, 0);
    lv_obj_set_style_text_align(s_toast, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_toast, LV_ALIGN_BOTTOM_MID, 0, -24);
  }
  lv_label_set_text(s_toast, text);
  lv_obj_set_style_bg_color(s_toast, lv_color_hex(color), 0);
  lv_obj_remove_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
  s_toast_sticky = duration_ms == TOAST_STICKY;
  s_toast_until_ms = millis() + duration_ms;
}

static void toast_tick(uint32_t now) {
  if (s_toast != nullptr && !s_toast_sticky && !lv_obj_has_flag(s_toast, LV_OBJ_FLAG_HIDDEN) &&
      (int32_t)(now - s_toast_until_ms) >= 0)
    lv_obj_add_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
}

// ============================================================
//  Commands — every control button asks for confirmation first
// ============================================================
using Hub = smartgen_hsc941::SmartgenHSC941;

struct CommandDef {
  uint16_t coil;
  const char *name;     // the action, as a verb: confirm button and toast prefix
  const char *title;
  const char *message;  // what will happen, including what the house loses
  bool danger;          // red confirm button for actions that drop the load / stop the engine
  bool needs_manual;    // the controller only acts on it in Manual mode
  // Outcome: "accepted" only means the controller took the command. When
  // `done` is set, the panel keeps watching until the machine has actually
  // done it, or says that it has not.
  bool (*done)(Hub *hub);
  const char *wait;
  const char *ok;
  const char *late;
};

static bool engine_stopping(Hub *hub) {
  auto *es = hub->get_engine_running_status_sensor();
  return hub->get_engine_rpm() <= 0.0f || (has_value(es) && es->state >= 10.0f);
}

static const CommandDef COMMANDS[] = {
    {0, "Start engine", "Start the engine?", "The generator will crank and run.", false, true,
     [](Hub *h) { return h->is_engine_running(); }, "Starting: waiting for the engine to run", "Engine is running",
     "Start was accepted, but the engine is not running yet"},
    {1, "Stop engine", "Stop the engine?",
     "The generator will shut down. If the house is running on it, the house loses that power.", true, false,
     engine_stopping, "Stopping: waiting for the engine to stop", "Engine is stopping",
     "Stop was accepted, but the engine is still running"},
    {3, "Switch to Auto", "Switch to Auto?",
     "The controller will start and stop the generator by itself when mains power fails and returns.", false, false,
     [](Hub *h) { return h->is_in_auto_mode(); }, "Switching to Auto", "Now in Auto",
     "Auto was accepted, but the controller has not changed mode"},
    {4, "Switch to Manual", "Switch to Manual?",
     "The generator will no longer start by itself if mains power fails.", false, false,
     [](Hub *h) { return h->is_in_manual_mode(); }, "Switching to Manual", "Now in Manual",
     "Manual was accepted, but the controller has not changed mode"},
    {6, "To generator", "Transfer the load to the generator?", "The house will be supplied by the generator.", false,
     true, [](Hub *h) { return h->is_gen_on_load(); }, "Transferring to the generator", "Load is on the generator",
     "Transfer was accepted, but the switch has not closed"},
    {5, "To mains", "Transfer the load to mains?",
     "The house will be supplied by mains. If mains is down, the house loses power.", true, true,
     [](Hub *h) { return !h->is_gen_on_load(); }, "Transferring to mains", "Load is off the generator",
     "Transfer was accepted, but the switch has not opened"},
    {7, "Reset faults", "Reset faults?",
     "Clears the controller's active alarms. A fault that is still present will come back.", false, false, nullptr,
     nullptr, "Fault reset accepted", nullptr},
};

static const CommandDef *find_command(uint16_t coil) {
  for (const auto &cmd : COMMANDS) {
    if (cmd.coil == coil)
      return &cmd;
  }
  return nullptr;
}

// Static hub pointer for the C event callbacks
static smartgen_hsc941::SmartgenHSC941 *s_hub = nullptr;

static lv_obj_t *s_modal = nullptr;
static const CommandDef *s_pending = nullptr;
static uint32_t s_modal_until_ms = 0;
static const uint32_t MODAL_TIMEOUT_MS = 15000;  // an unanswered prompt must not wait for a stray touch

// The command whose outcome is being watched. One at a time: a second command
// is refused until this one has been reported.
static struct {
  const CommandDef *cmd;
  bool accepted;
  uint32_t until_ms;
} s_track = {nullptr, false, 0};
static const uint32_t TRACK_TIMEOUT_MS = 30000;

// Why a command cannot be sent right now, or nullptr when it can.
static const char *blocked_reason(const CommandDef *cmd, char *buf, size_t len) {
  if (s_hub == nullptr || !s_hub->is_online())
    return "No contact with the controller";
  if (s_track.cmd != nullptr) {
    snprintf(buf, len, "Still waiting for \"%s\" to finish", s_track.cmd->name);
    return buf;
  }
  if (cmd->needs_manual && !s_hub->is_in_manual_mode()) {
    snprintf(buf, len, "\"%s\" works only in Manual mode", cmd->name);
    return buf;
  }
  return nullptr;
}

static void track_end(const char *text, bool good) {
  s_track.cmd = nullptr;
  toast(text, good ? TOAST_GOOD : TOAST_ERROR, good ? TOAST_MS : TOAST_LONG_MS);
}

// Called from the coil-write callback once the controller has answered.
static void command_answered(uint16_t coil, bool ok) {
  const CommandDef *cmd = find_command(coil);
  char buf[112];
  if (!ok) {
    const char *name = cmd != nullptr ? cmd->name : "Command";
    if (s_hub != nullptr && !s_hub->is_connected())
      snprintf(buf, sizeof(buf), "%s failed: %s", name, s_hub->get_link_error_text());
    else
      snprintf(buf, sizeof(buf), "%s failed: the controller did not accept it", name);
    if (s_track.cmd == cmd)
      s_track.cmd = nullptr;
    toast(buf, TOAST_ERROR, TOAST_LONG_MS);
    return;
  }
  if (cmd == nullptr) {
    snprintf(buf, sizeof(buf), "Command %u: accepted", coil);
    toast(buf, TOAST_GOOD);
  } else if (s_track.cmd == cmd && cmd->done != nullptr) {
    // Sent from this panel: keep watching until the machine has done it
    s_track.accepted = true;
    s_track.until_ms = millis() + TRACK_TIMEOUT_MS;
    toast(cmd->wait, TOAST_NEUTRAL, TOAST_STICKY);
  } else {
    if (s_track.cmd == cmd)
      s_track.cmd = nullptr;
    if (cmd->done == nullptr) {
      toast(cmd->ok, TOAST_GOOD);
    } else {
      // Sent from the dashboard or Home Assistant, which report their own outcome
      snprintf(buf, sizeof(buf), "%s: accepted", cmd->name);
      toast(buf, TOAST_GOOD);
    }
  }
}

// Once a second: has the command we are watching taken effect?
static void track_tick(uint32_t now, bool live) {
  const CommandDef *cmd = s_track.cmd;
  if (cmd == nullptr)
    return;
  char buf[112];
  if (!live) {
    snprintf(buf, sizeof(buf), "Lost contact before \"%s\" could be confirmed", cmd->name);
    track_end(buf, false);
  } else if (s_track.accepted && cmd->done(s_hub)) {
    track_end(cmd->ok, true);
  } else if ((int32_t)(now - s_track.until_ms) >= 0) {
    if (s_track.accepted) {
      track_end(cmd->late, false);
    } else {
      snprintf(buf, sizeof(buf), "%s: no answer from the controller", cmd->name);
      track_end(buf, false);
    }
  }
}

static void modal_close() {
  if (s_modal != nullptr) {
    // Async: this is called from the event handler of one of the modal's own buttons
    lv_obj_delete_async(s_modal);
    s_modal = nullptr;
  }
  s_pending = nullptr;
}

static void modal_cancel_cb(lv_event_t *e) { modal_close(); }

// ---- Chargers tab: the load controller's hold and limit ----
static void show_confirm(const CommandDef *cmd);
// Not controller commands: they reuse the confirmation prompt only.
static const CommandDef CHG_HOLD = {0xFFFF, "Hold charging", "Hold charging?",
                                    "The chargers are paused and stay paused\nuntil you release them.", false, false,
                                    nullptr, nullptr, nullptr, nullptr};
static const CommandDef CHG_RELEASE = {0xFFFE, "Release hold", "Release the chargers?",
                                       "Charging starts again: at once on house power,\none charger at a time on the generator.",
                                       false, false, nullptr, nullptr, nullptr, nullptr};
static float s_chg_want = NAN;     // limit being dialled in, A
static uint32_t s_chg_want_ms = 0; // last tap
static bool s_chg_unsent = false;
static const uint32_t CHG_SEND_AFTER_MS = 600;  // one command for a burst of taps: each is a flash write in the charger
static const uint32_t CHG_WANT_KEEP_MS = 8000;

static smartgen_hsc941::LoadController *chg_load() { return s_hub != nullptr ? s_hub->get_load_controller() : nullptr; }

static void chg_hold_cb(lv_event_t *e) {
  smartgen_hsc941::LoadView v;
  auto *load = chg_load();
  if (load == nullptr || !load->get_view(&v)) {
    toast("The chargers are not set up", TOAST_NEUTRAL);
    return;
  }
  show_confirm(v.hold ? &CHG_RELEASE : &CHG_HOLD);
}

static void chg_step_cb(lv_event_t *e) {
  const int delta = (int) (intptr_t) lv_event_get_user_data(e);
  smartgen_hsc941::LoadView v;
  auto *load = chg_load();
  if (load == nullptr || !load->get_view(&v) || std::isnan(v.limit)) {
    toast("The chargers have not reported their limit yet", TOAST_NEUTRAL);
    return;
  }
  float want = (std::isnan(s_chg_want) ? v.limit : s_chg_want) + (float) delta;
  want = std::min(v.max, std::max(v.min, want));
  s_chg_want = want;
  s_chg_want_ms = millis();
  s_chg_unsent = true;
  set_textf(objects.chg_limit_label, "%.0f A", want);
}

static void chg_tick(uint32_t now) {
  if (s_chg_unsent && (now - s_chg_want_ms) >= CHG_SEND_AFTER_MS) {
    s_chg_unsent = false;
    auto *load = chg_load();
    if (load != nullptr)
      load->set_limit(s_chg_want);
  }
}

static void modal_confirm_cb(lv_event_t *e) {
  const CommandDef *cmd = s_pending;
  modal_close();
  if (cmd == &CHG_HOLD || cmd == &CHG_RELEASE) {
    auto *load = chg_load();
    if (load != nullptr) {
      load->set_hold(cmd == &CHG_HOLD);
      toast(cmd == &CHG_HOLD ? "Chargers held" : "Hold released", TOAST_GOOD);
    }
    return;
  }
  if (cmd == nullptr || s_hub == nullptr)
    return;
  // The link may have dropped, or the mode changed, while the prompt was open
  char buf[96];
  const char *reason = blocked_reason(cmd, buf, sizeof(buf));
  if (reason != nullptr) {
    toast(reason, TOAST_NEUTRAL);
    return;
  }
  // Queued, not blocking: the write goes out on the hub's poll task and its
  // outcome comes back through the coil-write callback (see setup()).
  s_track.cmd = cmd;
  s_track.accepted = false;
  s_track.until_ms = millis() + TRACK_TIMEOUT_MS;
  s_hub->queue_coil_write(cmd->coil, true);
  snprintf(buf, sizeof(buf), "%s: sending", cmd->name);
  toast(buf, TOAST_NEUTRAL, TOAST_STICKY);
}

static lv_obj_t *modal_button(lv_obj_t *parent, const char *text, uint32_t color, lv_align_t align, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_button_create(parent);
  lv_obj_set_size(btn, 220, 72);
  lv_obj_align(btn, align, 0, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(color), 0);
  lv_obj_set_style_radius(btn, 10, 0);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *label = lv_label_create(btn);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
  lv_obj_center(label);
  return btn;
}

static void show_confirm(const CommandDef *cmd) {
  if (s_modal != nullptr)
    return;
  s_pending = cmd;
  s_modal_until_ms = millis() + MODAL_TIMEOUT_MS;

  // Full-screen scrim on the top layer: dims the UI and swallows touches
  s_modal = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_modal);
  lv_obj_set_size(s_modal, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(s_modal, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(s_modal, LV_OPA_60, 0);
  lv_obj_add_flag(s_modal, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(s_modal, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *panel = lv_obj_create(s_modal);
  lv_obj_set_size(panel, 520, 280);
  lv_obj_center(panel);
  lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(panel, lv_color_hex(COLOR_PANEL), 0);
  lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(panel, lv_color_hex(cmd->danger ? COLOR_BAD : COLOR_OK), 0);
  lv_obj_set_style_border_width(panel, 2, 0);
  lv_obj_set_style_radius(panel, 14, 0);
  lv_obj_set_style_pad_all(panel, 24, 0);

  lv_obj_t *title = lv_label_create(panel);
  lv_label_set_text(title, cmd->title);
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(0xffffff), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

  lv_obj_t *msg = lv_label_create(panel);
  lv_label_set_text(msg, cmd->message);
  lv_obj_set_style_text_font(msg, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(msg, lv_color_hex(0xd3d3d3), 0);
  lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(msg, LV_PCT(100));
  lv_obj_align(msg, LV_ALIGN_TOP_MID, 0, 52);

  modal_button(panel, "Cancel", 0x4b5563, LV_ALIGN_BOTTOM_LEFT, modal_cancel_cb);
  // The button names the action, so the choice reads without the title
  modal_button(panel, cmd->name, cmd->danger ? 0xdc2626 : 0x16a34a, LV_ALIGN_BOTTOM_RIGHT, modal_confirm_cb);
}

static void modal_tick(uint32_t now) {
  if (s_modal != nullptr && (int32_t)(now - s_modal_until_ms) >= 0)
    modal_close();
}

// Control buttons fire inside ui_tick() on the main loop; user data is the CommandDef
static void command_button_cb(lv_event_t *e) {
  const auto *cmd = static_cast<const CommandDef *>(lv_event_get_user_data(e));
  if (cmd == nullptr)
    return;
  char buf[96];
  const char *reason = blocked_reason(cmd, buf, sizeof(buf));
  if (reason != nullptr) {
    toast(reason, TOAST_NEUTRAL);
    return;
  }
  show_confirm(cmd);
}

// ============================================================
//  Alarm table — status coils from protocol Table 3
// ============================================================
struct AlarmDef {
  uint8_t coil;
  bool shutdown;  // true = shutdown alarm (red), false = warning (amber)
  const char *text;
};

static const AlarmDef ALARMS[] = {
    {8, true, "Emergency stop"},
    {48, true, "Emergency stop input active"},
    {9, true, "Overspeed shutdown"},
    {10, true, "Underspeed shutdown"},
    {11, true, "Loss of speed signal shutdown"},
    {12, true, "Generator over-frequency shutdown"},
    {13, true, "Generator under-frequency shutdown"},
    {14, true, "Generator over-voltage shutdown"},
    {15, true, "Generator under-voltage shutdown"},
    {16, true, "Generator over-current shutdown"},
    {17, true, "Crank failure"},
    {64, true, "High temperature shutdown"},
    {18, true, "High temperature shutdown (input)"},
    {65, true, "Low oil pressure shutdown"},
    {19, true, "Low oil pressure shutdown (input)"},
    {20, true, "No generation shutdown"},
    {21, true, "External shutdown input"},
    {22, true, "Low fuel level shutdown (input)"},
    {23, true, "Low coolant level shutdown (input)"},
    {46, true, "Low engine oil level shutdown (input)"},
    {40, true, "Aux sensor shutdown"},
    {44, true, "Temperature sensor open shutdown"},
    {45, true, "Oil pressure sensor open shutdown"},
    {47, true, "Aux sensor open shutdown"},
    {80, false, "High temperature warning"},
    {24, false, "High temperature warning (input)"},
    {81, false, "Low oil pressure warning"},
    {25, false, "Low oil pressure warning (input)"},
    {27, false, "Stop failure warning"},
    {28, false, "Low fuel level warning (input)"},
    {29, false, "Charging failure warning"},
    {30, false, "Battery under-voltage warning"},
    {31, false, "Battery over-voltage warning"},
    {32, false, "External warning input"},
    {33, false, "Loss of speed signal warning"},
    {34, false, "Low coolant level warning (input)"},
    {35, false, "Temperature sensor open warning"},
    {36, false, "Oil pressure sensor open warning"},
    {37, false, "Aux sensor open warning"},
    {38, false, "Aux sensor warning"},
};
static const uint8_t COIL_COMMON_WARNING = 1;
static const uint8_t COIL_COMMON_SHUTDOWN = 2;
static const uint8_t COIL_ESTOP_INPUT = 48;

// ============================================================
//  Setup / loop
// ============================================================
void SmartgenHSC941Display::setup() {
  ESP_LOGI(TAG, "Initializing EEZ Studio UI...");
  s_hub = this->hub_;

  ui_init();

  // Tab names at reading size; the bar's height is set in the EEZ project
  lv_obj_t *tab_bar = lv_tabview_get_tab_bar(objects.tabs);
  lv_obj_set_style_text_font(tab_bar, &lv_font_montserrat_18, LV_PART_MAIN);
  lv_obj_set_style_bg_color(tab_bar, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);

  // Wire the control buttons — each opens a confirmation prompt
  struct {
    lv_obj_t *button;
    uint16_t coil;
  } buttons[] = {
      {objects.start_button, 0},  {objects.stop_button, 1},    {objects.auto_button, 3},
      {objects.manual_button, 4}, {objects.xfer_on_button, 6}, {objects.xfer_off_button, 5},
      {objects.reset_button, 7},
  };
  for (auto &b : buttons)
    lv_obj_add_event_cb(b.button, command_button_cb, LV_EVENT_CLICKED, (void *) find_command(b.coil));

  // Chargers tab: a tap is 1 A, holding the button steps 5 A at a time.
  lv_obj_add_event_cb(objects.chg_hold_button, chg_hold_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(objects.chg_minus_button, chg_step_cb, LV_EVENT_SHORT_CLICKED, (void *) (intptr_t) -1);
  lv_obj_add_event_cb(objects.chg_plus_button, chg_step_cb, LV_EVENT_SHORT_CLICKED, (void *) (intptr_t) 1);
  lv_obj_add_event_cb(objects.chg_minus_button, chg_step_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *) (intptr_t) -5);
  lv_obj_add_event_cb(objects.chg_plus_button, chg_step_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *) (intptr_t) 5);
  // No chargers configured: take the tab off the bar.
  if (this->hub_ == nullptr || this->hub_->get_load_controller() == nullptr) {
    lv_obj_t *tab_button = lv_obj_get_child(tab_bar, lv_obj_get_index(objects.chargers));
    if (tab_button != nullptr)
      lv_obj_add_flag(tab_button, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(objects.chg_status_label, "The chargers are not set up");
  }

  // Report the outcome of every command (including ones sent from the web
  // dashboard or Home Assistant) once the controller has answered.
  if (this->hub_ != nullptr) {
    this->hub_->add_on_coil_write_callback([](uint16_t coil, bool ok) { command_answered(coil, ok); });
  }

  // Remember the designed colours so "back to normal" restores them
  this->text_normal_water_ = lv_obj_get_style_text_color(objects.water_temp_label, LV_PART_MAIN);
  this->text_normal_oil_ = lv_obj_get_style_text_color(objects.oil_pressure_label, LV_PART_MAIN);
  this->text_normal_battery_ = lv_obj_get_style_text_color(objects.battery_voltage_label, LV_PART_MAIN);

  ESP_LOGI(TAG, "EEZ UI initialized, buttons wired");
}

void SmartgenHSC941Display::dump_config() {
  ESP_LOGCONFIG(TAG, "SmartGen HSC941 Display:");
  ESP_LOGCONFIG(TAG, "  Units: %s, %s, %s clock", this->fahrenheit_ ? "°F" : "°C",
                this->pressure_unit_ == PRESSURE_PSI ? "psi" : this->pressure_unit_ == PRESSURE_BAR ? "bar" : "kPa",
                this->clock_24h_ ? "24h" : "12h");
  ESP_LOGCONFIG(TAG, "  Phases: %s", this->is_single_phase_() ? "single/split" : "three");
  ESP_LOGCONFIG(TAG, "  Voltage range: %d-%d V", this->voltage_min_, this->voltage_max_);
  ESP_LOGCONFIG(TAG, "  Nominal frequency: %d Hz", this->nominal_frequency_);
}

bool SmartgenHSC941Display::is_single_phase_() const {
  if (this->single_phase_set_)
    return this->single_phase_;
#ifdef USE_SMARTGEN_HSC941_WEB
  if (this->web_)
    return this->web_->is_single_phase();
#endif
  return true;
}

void SmartgenHSC941Display::loop() {
  ui_tick();

  uint32_t now = millis();
  toast_tick(now);
  modal_tick(now);
  chg_tick(now);

  if (now - this->last_update_ms_ < UPDATE_INTERVAL_MS)
    return;
  this->last_update_ms_ = now;

  // Values are only shown while the hub has current data. Without this the
  // panel would keep displaying the last RPM/voltage it saw after the link to
  // the controller drops.
  this->live_ = this->hub_ != nullptr && this->hub_->is_online();
  track_tick(now, this->live_);

  this->update_gauges_();
  this->update_engine_data_();
  this->update_power_tab_();
  this->update_alarms_();
  this->update_status_bar_();
  this->update_event_log_();
  this->update_chargers_();
}

// ============================================================
//  Chargers tab
// ============================================================
void SmartgenHSC941Display::update_chargers_() {
  smartgen_hsc941::LoadView v;
  auto *load = chg_load();
  if (load == nullptr)
    return;
  if (!load->get_view(&v)) {
    set_text(objects.chg_status_label, "Waiting for data");
    return;
  }
  const bool offline = strcmp(v.key, "offline") == 0;
  const bool problem = offline || strcmp(v.key, "no_response") == 0 || strcmp(v.key, "no_ac") == 0 ||
                       strcmp(v.key, "link_lost") == 0;
  if (!std::isnan(v.reduced_to))
    set_textf(objects.chg_status_label, "%s: %.0f A", v.text, v.reduced_to);
  else
    set_text(objects.chg_status_label, v.text);
  set_text_color(objects.chg_status_label,
                 lv_color_hex(problem ? COLOR_BAD : strcmp(v.key, "reduced") == 0 ? COLOR_WARN : COLOR_TEXT));
  if (std::isnan(v.voltage))
    set_text(objects.chg_battery_label, "Battery --");
  else
    set_textf(objects.chg_battery_label, "Battery %.1f V", v.voltage);

  struct {
    lv_obj_t *panel, *name, *note, *power, *current;
  } slots[] = {
      {objects.chg_a_panel, objects.chg_a_name, objects.chg_a_state, objects.chg_a_power, objects.chg_a_current},
      {objects.chg_b_panel, objects.chg_b_name, objects.chg_b_state, objects.chg_b_power, objects.chg_b_current},
  };
  for (uint8_t i = 0; i < 2; i++) {
    auto &s = slots[i];
    set_hidden(s.panel, i >= v.count);
    if (i >= v.count)
      continue;
    const auto &it = v.items[i];
    set_textf(s.name, "Charger %s", it.name);
    set_text(s.note, it.note);
    set_text_color(s.note, lv_color_hex(!it.ok ? COLOR_BAD : it.charging ? COLOR_OK : COLOR_MUTED));
    if (std::isnan(it.power))
      set_text(s.power, "--");
    else
      set_textf(s.power, "%.0f W", it.power);
    if (std::isnan(it.current))
      set_text(s.current, "--");
    else
      set_textf(s.current, "%.1f A", it.current);
  }

  // The limit being dialled in is shown until the chargers report it.
  const uint32_t now = millis();
  if (!std::isnan(s_chg_want) && !s_chg_unsent &&
      (v.limit == s_chg_want || (now - s_chg_want_ms) >= CHG_WANT_KEEP_MS))
    s_chg_want = NAN;
  const float limit = std::isnan(s_chg_want) ? v.limit : s_chg_want;
  if (std::isnan(limit)) {
    set_text(objects.chg_limit_label, "--");
    set_text(objects.chg_total_label, "");
  } else {
    set_textf(objects.chg_limit_label, "%.0f A", limit);
    if (v.count > 1)
      set_textf(objects.chg_total_label, "%.0f A total", limit * v.count);
    else
      set_text(objects.chg_total_label, "");
  }
  const bool live = !offline && !std::isnan(limit);
  set_enabled(objects.chg_minus_button, live && limit > v.min);
  set_enabled(objects.chg_plus_button, live && limit < v.max);
  set_enabled(objects.chg_hold_button, !offline);
  set_text(objects.chg_hold_label, v.hold ? "Release hold" : "Hold charging");
  set_bg_color(objects.chg_hold_button, lv_color_hex(v.hold ? COLOR_BAR : COLOR_PANEL));
}

void SmartgenHSC941Display::show_(lv_obj_t *label, sensor::Sensor *s, const char *fmt, float scale, float offset) {
  if (!this->live_ || !has_value(s)) {
    set_text(label, NO_VALUE);
    return;
  }
  char buf[32];
  snprintf(buf, sizeof(buf), fmt, s->state * scale + offset);
  set_text(label, buf);
}

// ============================================================
//  Gauge Updates
// ============================================================
void SmartgenHSC941Display::update_gauges_() {
  if (!this->hub_)
    return;

  // Out-of-range colouring only means something while the engine is running;
  // a stopped generator reading 0 V / 0 Hz is not a fault.
  const bool running = this->live_ && this->hub_->is_engine_running();
  const lv_color_t text = lv_color_hex(COLOR_TEXT);
  const lv_color_t bar = lv_color_hex(COLOR_BAR);

  // ---- Voltage ----
  // The headline is the voltage the installation is named for: L1-L2 on a
  // single/split-phase set (e.g. 240 V), phase A to neutral otherwise. The
  // line under it gives each leg.
  const bool single = this->is_single_phase_();
  bool line_to_line = this->voltage_source_ == VOLTAGE_SOURCE_LINE_TO_LINE ||
                      (this->voltage_source_ == VOLTAGE_SOURCE_AUTO && single);
  sensor::Sensor *vs = line_to_line ? this->hub_->get_gen_voltage_ab_sensor() : nullptr;
  if (vs == nullptr)
    vs = this->hub_->get_gen_voltage_a_sensor();
  int v_level = 0;
  if (this->live_ && has_value(vs)) {
    set_textf(objects.voltage_value, "%.0f", vs->state);
    if (running) {
      float nominal = (this->voltage_min_ + this->voltage_max_) / 2.0f;
      float deviation = fabsf(vs->state - nominal) / nominal;
      v_level = deviation > 0.10f ? 2 : deviation > 0.05f ? 1 : 0;
    }
  } else {
    set_text(objects.voltage_value, NO_VALUE);
  }
  set_text_color(objects.voltage_value, level_color(v_level, text));
  {
    sensor::Sensor *legs[] = {this->hub_->get_gen_voltage_a_sensor(), this->hub_->get_gen_voltage_b_sensor(),
                              this->hub_->get_gen_voltage_c_sensor()};
    const int count = single ? 2 : 3;
    char note[48] = "";
    size_t used = 0;
    for (int i = 0; i < count && this->live_; i++) {
      if (!has_value(legs[i])) {
        note[0] = '\0';
        break;
      }
      used += snprintf(note + used, sizeof(note) - used, "%sL%d %.0f V", i ? ", " : "", i + 1, legs[i]->state);
      if (used >= sizeof(note))
        break;
    }
    set_text(objects.voltage_note, note);
  }

  // ---- Frequency, with engine speed under it ----
  auto *fs = this->hub_->get_gen_frequency_sensor();
  int f_level = 0;
  if (this->live_ && has_value(fs)) {
    set_textf(objects.frequency_value, "%.1f", fs->state);
    if (running) {
      float deviation = fabsf(fs->state - (float) this->nominal_frequency_);
      f_level = deviation > 3.0f ? 2 : deviation > 1.0f ? 1 : 0;
    }
  } else {
    set_text(objects.frequency_value, NO_VALUE);
  }
  set_text_color(objects.frequency_value, level_color(f_level, text));

  auto *rs = this->hub_->get_engine_speed_sensor();
  if (this->live_ && has_value(rs)) {
    set_textf(objects.frequency_note, "%.0f RPM", rs->state);
    set_textf(objects.speed_label, "%.0f RPM", rs->state);
  } else {
    set_text(objects.frequency_note, "");
    set_text(objects.speed_label, NO_VALUE);
  }

  // ---- Load, with active power under it ----
  auto *ls = this->hub_->get_output_load_percent_sensor();
  int l_level = 0;
  if (this->live_ && has_value(ls)) {
    set_textf(objects.load_value, "%.0f", ls->state);
    set_bar(objects.load_bar_fill, ls->state);
    l_level = ls->state > 100.0f ? 2 : ls->state >= 85.0f ? 1 : 0;
  } else {
    set_text(objects.load_value, NO_VALUE);
    set_bar(objects.load_bar_fill, 0);
  }
  set_text_color(objects.load_value, level_color(l_level, text));
  set_bg_color(objects.load_bar_fill, level_color(l_level, bar));
  auto *kw = this->hub_->get_total_active_power_sensor();
  if (this->live_ && has_value(kw))
    set_textf(objects.load_note, "%.1f kW", kw->state);
  else
    set_text(objects.load_note, "");

  // ---- Fuel ----
  // The level sensor reports percent. With a tank size (from the web
  // component) the headline is the quantity left in the tank's unit and the
  // line under it the percentage; without one the headline is the percentage.
  // Independent of the Modbus link.
  sensor::Sensor *fuel_src = this->fuel_sensor_;
  float tank_size = 0;
  float burn_rate = 0;
  const char *unit = "%";

#ifdef USE_SMARTGEN_HSC941_WEB
  if (this->web_) {
    if (!fuel_src) fuel_src = this->web_->get_fuel_level_sensor();
    tank_size = this->web_->get_tank_size();
    burn_rate = this->web_->get_effective_burn_rate();
    if (tank_size > 0)
      unit = this->web_->get_fuel_unit() == "gph" ? "gal" : "L";
  }
#endif
  set_text(objects.fuel_unit_label, unit);

  int fuel_level = 0;
  if (has_value(fuel_src)) {
    float pct = fuel_src->state;
    float remaining = tank_size > 0 ? pct * tank_size / 100.0f : pct;
    set_textf(objects.fuel_value, "%.0f", remaining);
    set_bar(objects.fuel_bar_fill, pct);
    if (tank_size > 0)
      set_textf(objects.fuel_note, "%.0f%% of the tank", pct);
    else
      set_text(objects.fuel_note, "");
    fuel_level = pct < 10.0f ? 2 : pct < 25.0f ? 1 : 0;

    if (tank_size > 0 && burn_rate > 0 && remaining > 0) {
      float hours = remaining / burn_rate;
      if (hours >= 24) {
        set_textf(objects.estimated_runtime_label, "%.0fd %.0fh", floorf(hours / 24), fmodf(hours, 24));
      } else {
        set_textf(objects.estimated_runtime_label, "%.1f h", hours);
      }
    } else {
      set_text(objects.estimated_runtime_label, NO_VALUE);
    }
  } else {
    set_text(objects.fuel_value, NO_VALUE);
    set_bar(objects.fuel_bar_fill, 0);
    set_text(objects.fuel_note, "");
    set_text(objects.estimated_runtime_label, NO_VALUE);
  }
  set_text_color(objects.fuel_value, level_color(fuel_level, text));
  set_bg_color(objects.fuel_bar_fill, level_color(fuel_level, bar));
}

// ============================================================
//  Engine Data Updates
// ============================================================
void SmartgenHSC941Display::update_engine_data_() {
  if (!this->hub_)
    return;

  const bool running = this->live_ && this->hub_->is_engine_running();

  // Coolant temperature (controller reports °C)
  auto *wt = this->hub_->get_water_temp_sensor();
  if (this->fahrenheit_)
    this->show_(objects.water_temp_label, wt, "%.0f °F", 1.8f, 32.0f);
  else
    this->show_(objects.water_temp_label, wt, "%.0f °C");
  {
    int level = 0;
    if (this->live_ && has_value(wt))
      level = wt->state >= 105.0f ? 2 : wt->state >= 95.0f ? 1 : 0;
    set_text_color(objects.water_temp_label, level_color(level, this->text_normal_water_));
  }

  // Oil pressure (controller reports kPa)
  auto *op = this->hub_->get_oil_pressure_sensor();
  switch (this->pressure_unit_) {
    case PRESSURE_PSI:
      this->show_(objects.oil_pressure_label, op, "%.0f psi", 0.1450377f);
      break;
    case PRESSURE_BAR:
      this->show_(objects.oil_pressure_label, op, "%.1f bar", 0.01f);
      break;
    default:
      this->show_(objects.oil_pressure_label, op, "%.0f kPa");
      break;
  }
  {
    int level = 0;
    if (running && has_value(op))
      level = op->state < 100.0f ? 2 : op->state < 150.0f ? 1 : 0;
    set_text_color(objects.oil_pressure_label, level_color(level, this->text_normal_oil_));
  }

  // Battery — thresholds scale for 12 V and 24 V systems
  auto *bv = this->hub_->get_battery_voltage_sensor();
  this->show_(objects.battery_voltage_label, bv, "%.1f V");
  {
    int level = 0;
    if (this->live_ && has_value(bv)) {
      float per_12v = bv->state > 18.0f ? bv->state / 2.0f : bv->state;
      level = (per_12v < 11.5f || per_12v > 15.5f) ? 2 : per_12v < 12.0f ? 1 : 0;
    }
    set_text_color(objects.battery_voltage_label, level_color(level, this->text_normal_battery_));
  }

  this->show_(objects.charge_voltage_label, this->hub_->get_charge_voltage_sensor(), "%.1f V");
  this->show_(objects.aux_sensor_label, this->hub_->get_aux_sensor_1(), "%.1f");

  auto *es = this->hub_->get_engine_running_status_sensor();
  if (this->live_ && has_value(es)) {
    set_text(objects.engine_state_label, smartgen_hsc941::SmartgenHSC941::engine_state_text((int) es->state));
  } else {
    set_text(objects.engine_state_label, NO_VALUE);
  }

  const bool mode_auto = this->live_ && this->hub_->is_in_auto_mode();
  const bool mode_manual = this->live_ && this->hub_->is_in_manual_mode();
  const bool mode_stop = this->live_ && this->hub_->is_in_stop_mode();
  // Highlight the button for the controller's current mode
  // Highlight colour follows the lamp rule: green only for the mode that
  // will start the generator by itself, amber for the two that will not.
  set_btn_active(objects.stop_button, mode_stop, COLOR_WARN);
  set_btn_active(objects.auto_button, mode_auto, COLOR_OK);
  set_btn_active(objects.manual_button, mode_manual, COLOR_WARN);

  // No commands can be sent while the controller is unreachable
  set_enabled(objects.stop_button, this->live_);
  set_enabled(objects.auto_button, this->live_);
  set_enabled(objects.manual_button, this->live_);
  set_enabled(objects.reset_button, this->live_);

  // Start and the transfer switch only respond in manual mode
  set_enabled(objects.start_button, mode_manual);
  set_enabled(objects.xfer_on_button, mode_manual);
  set_enabled(objects.xfer_off_button, mode_manual);

  const bool on_load = this->live_ && this->hub_->is_gen_on_load();
  set_btn_active(objects.xfer_on_button, on_load, COLOR_OK);
  set_btn_active(objects.xfer_off_button, this->live_ && !on_load, COLOR_TEXT);
}

// ============================================================
//  Power Tab Updates
// ============================================================
void SmartgenHSC941Display::update_power_tab_() {
  if (!this->hub_)
    return;

  const bool single = this->is_single_phase_();

  auto show_amp_kw = [this](lv_obj_t *label, sensor::Sensor *amps, sensor::Sensor *kw) {
    // A missing reading is shown as missing, never as zero
    char a[16] = "--", k[16] = "--";
    if (this->live_ && has_value(amps))
      snprintf(a, sizeof(a), "%.1f", amps->state);
    if (this->live_ && has_value(kw))
      snprintf(k, sizeof(k), "%.1f", kw->state);
    set_textf(label, "%s A | %s kW", a, k);
  };

  // Split phase: L1 + L2 and the L1-L2 voltage. Three phase: everything.
  set_hidden(objects.l2_panel, false);
  set_hidden(objects.l1_l2_panel, false);
  set_hidden(objects.l3_panel, single);
  set_hidden(objects.l1_l3_panel, single);
  set_hidden(objects.l2_l3_panel, single);

  this->show_(objects.l1_volts_label, this->hub_->get_gen_voltage_a_sensor(), "%.1f V");
  show_amp_kw(objects.l1_amp_watt_label, this->hub_->get_phase_a_current_sensor(),
              this->hub_->get_phase_a_active_power_sensor());

  this->show_(objects.l2_volts_label, this->hub_->get_gen_voltage_b_sensor(), "%.1f V");
  show_amp_kw(objects.l2_amp_watt_label, this->hub_->get_phase_b_current_sensor(),
              this->hub_->get_phase_b_active_power_sensor());

  this->show_(objects.l1_l2_label, this->hub_->get_gen_voltage_ab_sensor(), "%.0f V");

  if (!single) {
    this->show_(objects.l3_volt_label, this->hub_->get_gen_voltage_c_sensor(), "%.1f V");
    show_amp_kw(objects.l3_amp_watt_label, this->hub_->get_phase_c_current_sensor(),
                this->hub_->get_phase_c_active_power_sensor());
    this->show_(objects.l2_l3_label, this->hub_->get_gen_voltage_bc_sensor(), "%.0f V");  // UBC = L2-L3
    this->show_(objects.l1_l3_label, this->hub_->get_gen_voltage_ca_sensor(), "%.0f V");  // UCA = L3-L1
  }

  this->show_(objects.active_power_label, this->hub_->get_total_active_power_sensor(), "%.1f kW");
  this->show_(objects.reactive_power_label, this->hub_->get_reactive_power_sensor(), "%.1f kVAR");
  this->show_(objects.apparent_power_label, this->hub_->get_apparent_power_sensor(), "%.1f kVA");
  this->show_(objects.power_factor_label, this->hub_->get_power_factor_sensor(), "%.2f");
  this->show_(objects.frequency_label, this->hub_->get_gen_frequency_sensor(), "%.1f Hz");
}

// ============================================================
//  Alarm Updates — names every active shutdown and warning
// ============================================================
void SmartgenHSC941Display::update_alarms_() {
  if (!this->hub_)
    return;

  // Rebuild only when the status coils (or the link state) changed
  const uint8_t *coils = this->hub_->get_coil_snapshot();
  if (this->alarms_drawn_ && this->live_ == this->prev_alarm_live_ &&
      memcmp(coils, this->prev_alarm_coils_, sizeof(this->prev_alarm_coils_)) == 0)
    return;
  this->alarms_drawn_ = true;
  this->prev_alarm_live_ = this->live_;
  memcpy(this->prev_alarm_coils_, coils, sizeof(this->prev_alarm_coils_));

  lv_obj_clean(objects.alarm_list);

  auto add_alarm = [](const char *symbol, const char *text, uint32_t color) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s %s", symbol, text);
    lv_obj_t *item = add_list_item(objects.alarm_list, buf);
    lv_obj_set_style_text_color(item, lv_color_hex(color), 0);
  };

  if (!this->live_) {
    add_alarm(LV_SYMBOL_CLOSE, "No data from controller", COLOR_MUTED);
    return;
  }

  bool any_shutdown = false, any_warning = false;
  // Shutdowns first, then warnings (the table is ordered that way)
  for (const auto &alarm : ALARMS) {
    if (!this->hub_->get_coil(alarm.coil))
      continue;
    add_alarm(LV_SYMBOL_WARNING, alarm.text, alarm.shutdown ? COLOR_BAD : COLOR_WARN);
    (alarm.shutdown ? any_shutdown : any_warning) = true;
  }

  // The controller's summary flags, in case it raises one with no specific cause set
  if (!any_shutdown && this->hub_->get_coil(COIL_COMMON_SHUTDOWN)) {
    add_alarm(LV_SYMBOL_WARNING, "Shutdown alarm active", COLOR_BAD);
    any_shutdown = true;
  }
  if (!any_warning && this->hub_->get_coil(COIL_COMMON_WARNING)) {
    add_alarm(LV_SYMBOL_WARNING, "Warning active", COLOR_WARN);
    any_warning = true;
  }

  if (!any_shutdown && !any_warning)
    add_alarm(LV_SYMBOL_OK, "All Normal", COLOR_OK);
}

// ============================================================
//  Status Bar Updates
// ============================================================
void SmartgenHSC941Display::update_status_bar_() {
  if (!this->hub_)
    return;

  // Controller link. The header badge is narrow, so it gets a short form of
  // the reason; the full text goes in a toast when the link drops.
  const smartgen_hsc941::LinkError link_error = this->hub_->get_link_error();
  const char *link_text = LV_SYMBOL_CLOSE " Disconnected";
  switch (link_error) {
    case smartgen_hsc941::LINK_NO_NETWORK:
      link_text = LV_SYMBOL_CLOSE " No network";
      break;
    case smartgen_hsc941::LINK_GATEWAY_UNREACHABLE:
    case smartgen_hsc941::LINK_GATEWAY_SILENT:
      link_text = LV_SYMBOL_CLOSE " No gateway";
      break;
    case smartgen_hsc941::LINK_NO_RESPONSE:
    case smartgen_hsc941::LINK_CONTROLLER_SILENT:
      link_text = LV_SYMBOL_CLOSE " No controller";
      break;
    case smartgen_hsc941::LINK_BAD_RESPONSE:
      link_text = LV_SYMBOL_CLOSE " Bad reply";
      break;
    default:
      break;
  }
  static bool was_connected = true;
  static smartgen_hsc941::LinkError toasted_error = smartgen_hsc941::LINK_OK;
  const bool connected = this->hub_->is_connected();
  if (!connected && (was_connected || link_error != toasted_error) && link_error != smartgen_hsc941::LINK_OK) {
    char buf[64];
    snprintf(buf, sizeof(buf), "Link lost: %s", this->hub_->get_link_error_text());
    toast(buf, 0xb91c1c);
    toasted_error = link_error;
  }
  was_connected = connected;

  uint32_t link_color = COLOR_BAD;
  if (this->live_) {
    link_text = LV_SYMBOL_OK " Connected";
    link_color = COLOR_OK;
  } else if (this->hub_->is_connected()) {
    // Not failed yet, but no successful poll so far (boot)
    link_text = LV_SYMBOL_REFRESH " Connecting";
    link_color = COLOR_WARN;
  }
  set_text(objects.header_serial_connectivity_status, link_text);
  set_text_color(objects.header_serial_connectivity_status, lv_color_hex(link_color));
  set_border_color(objects.header_status_panel_1, lv_color_hex(link_color));

  // Mode / alarm badge
  // Unknown while offline: the link badge beside it carries the red and the reason
  char status_text[24] = "--";
  uint32_t status_color = COLOR_MUTED;
  bool shutdown = false;

  if (this->live_) {
    shutdown = this->hub_->is_any_shutdown() || this->hub_->get_coil(COIL_COMMON_SHUTDOWN);
    bool warning = this->hub_->get_coil(COIL_COMMON_WARNING);
    if (shutdown) {
      snprintf(status_text, sizeof(status_text), LV_SYMBOL_WARNING " ALARM");
      status_color = COLOR_BAD;
    } else {
      const char *mode = NO_VALUE;
      if (this->hub_->is_in_auto_mode()) {
        mode = "Auto";
        status_color = COLOR_OK;
      } else if (this->hub_->is_in_manual_mode()) {
        mode = "Manual";
        status_color = COLOR_WARN;
      } else if (this->hub_->is_in_stop_mode()) {
        // Amber, not red: nothing is wrong, but it will not start by itself
        mode = "Stop";
        status_color = COLOR_WARN;
      } else {
        status_color = COLOR_MUTED;
      }
      // A warning keeps the mode visible but flags it
      if (warning) {
        snprintf(status_text, sizeof(status_text), LV_SYMBOL_WARNING " %s", mode);
        if (status_color == COLOR_OK)
          status_color = COLOR_WARN;
      } else {
        snprintf(status_text, sizeof(status_text), "%s", mode);
      }
    }
  }

  set_text(objects.header_status_text, status_text);
  set_text_color(objects.header_status_text, lv_color_hex(status_color));
  set_border_color(objects.header_status_panel, lv_color_hex(status_color));
  set_alarm_pulse(objects.header_status_panel, shutdown);

  this->update_status_sentence_();

  // Time
  auto now = ::time(nullptr);
  auto *tm = ::localtime(&now);
  if (tm && tm->tm_year > 100) {
    if (this->clock_24h_) {
      set_textf(objects.header_time_label, "%02d:%02d", tm->tm_hour, tm->tm_min);
    } else {
      int hour = tm->tm_hour % 12;
      if (hour == 0) hour = 12;
      set_textf(objects.header_time_label, "%d:%02d %s", hour, tm->tm_min, tm->tm_hour >= 12 ? "PM" : "AM");
    }
  }
}

// ============================================================
//  Status sentence — the one-glance answer in the header
//  Same wording as the web dashboard's status band, kept short enough for
//  one line at 28 px; the alarm list below names every active alarm.
// ============================================================
// "Generator over-frequency shutdown" -> "over-frequency"
static void short_alarm_name(const char *text, char *out, size_t len) {
  std::string name = text;
  for (const char *cut : {"Generator ", " shutdown", " warning", " (input)", " input", " active"}) {
    auto pos = name.find(cut);
    if (pos != std::string::npos)
      name.erase(pos, strlen(cut));
  }
  snprintf(out, len, "%s", name.c_str());
}

static bool fits_one_line(lv_obj_t *label, const char *text) {
  const lv_font_t *font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
  int32_t space = lv_obj_get_style_text_letter_space(label, LV_PART_MAIN);
  lv_point_t size;
  lv_text_get_size(&size, text, font, space, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return size.x <= lv_obj_get_content_width(label);
}

void SmartgenHSC941Display::update_status_sentence_() {
  char text[64];
  uint32_t lamp = COLOR_UNLIT;

  if (!this->live_) {
    snprintf(text, sizeof(text), "%s",
             this->hub_->is_connected() ? "Connecting to the controller" : "No contact with the controller");
  } else {
    const AlarmDef *first_shutdown = nullptr;
    bool warning = this->hub_->get_coil(COIL_COMMON_WARNING);
    for (const auto &alarm : ALARMS) {
      if (!this->hub_->get_coil(alarm.coil))
        continue;
      if (!alarm.shutdown)
        warning = true;
      else if (first_shutdown == nullptr)
        first_shutdown = &alarm;
    }
    const bool shutdown =
        first_shutdown != nullptr || this->hub_->is_any_shutdown() || this->hub_->get_coil(COIL_COMMON_SHUTDOWN);

    // Engine phase from the controller's state machine, or from speed without it
    enum { OFF, STARTING, RUNNING, STOPPING } phase;
    auto *es = this->hub_->get_engine_running_status_sensor();
    if (has_value(es)) {
      int state = (int) es->state;
      phase = state <= 0 ? OFF : state <= 4 ? STARTING : state <= 9 ? RUNNING : STOPPING;
    } else {
      phase = this->hub_->is_engine_running() ? RUNNING : OFF;
    }

    if (this->hub_->is_emergency_stop() || this->hub_->get_coil(COIL_ESTOP_INPUT)) {
      snprintf(text, sizeof(text), "Emergency stop is active");
      lamp = COLOR_BAD;
    } else if (shutdown) {
      if (first_shutdown != nullptr) {
        char name[40];
        short_alarm_name(first_shutdown->text, name, sizeof(name));
        snprintf(text, sizeof(text), "Shut down: %s", name);
        // The header has one line. The red lamp already says it is a
        // shutdown, so a long name goes without the prefix.
        if (!fits_one_line(objects.status_label, text))
          snprintf(text, sizeof(text), "%s", name);
      } else {
        snprintf(text, sizeof(text), "Shut down by a fault");
      }
      lamp = COLOR_BAD;
    } else if (phase != OFF) {
      const char *what = phase == STARTING  ? "Starting"
                         : phase == STOPPING ? "Stopping"
                         : warning           ? "Running"
                         : this->hub_->is_gen_on_load() ? "Running and carrying the load"
                                                        : "Running, not carrying the load";
      snprintf(text, sizeof(text), warning ? "%s, with a warning" : "%s", what);
      lamp = warning ? COLOR_WARN : COLOR_OK;
    } else if (this->hub_->is_in_auto_mode()) {
      // The only resting state that is fully healthy: it will start by itself
      snprintf(text, sizeof(text), "%s", warning ? "Standing by, with a warning" : "Standing by in Auto");
      lamp = warning ? COLOR_WARN : COLOR_OK;
    } else {
      const bool manual = this->hub_->is_in_manual_mode();
      const bool stop = this->hub_->is_in_stop_mode();
      if (warning)
        snprintf(text, sizeof(text), "%s, with a warning", manual ? "In Manual" : stop ? "Stop mode" : "Stopped");
      else
        snprintf(text, sizeof(text), "%s", manual ? "Stopped, in Manual" : stop ? "Stopped, in Stop mode" : "Stopped");
      lamp = COLOR_WARN;
    }
  }

  set_text(objects.status_label, text);
  if (!lv_color_eq(lv_obj_get_style_bg_color(objects.status_lamp, LV_PART_MAIN), lv_color_hex(lamp)))
    lv_obj_set_style_bg_color(objects.status_lamp, lv_color_hex(lamp), LV_PART_MAIN);
}

// ============================================================
//  Event Log — reads from web component's shared log
// ============================================================
void SmartgenHSC941Display::update_event_log_() {
#ifdef USE_SMARTGEN_HSC941_WEB
  if (!this->web_)
    return;

  // Only rebuild when the log changed. The web component bumps a counter on
  // every change, so the (large) copy below is skipped on the usual no-change
  // refresh.
  uint32_t generation = this->web_->get_event_log_generation();
  if (this->event_log_drawn_ && generation == this->prev_event_generation_)
    return;
  this->event_log_drawn_ = true;
  this->prev_event_generation_ = generation;

  // Copy the log out of the web component under its lock — it is written from
  // both the main loop and the HTTP task, so we must never hold a reference.
  std::vector<smartgen_hsc941_web::EventEntry> log = this->web_->get_event_log_copy();

  lv_obj_clean(objects.event_log_list);

  // Show most recent events first (up to 50)
  size_t start = log.size() > 50 ? log.size() - 50 : 0;
  for (size_t i = log.size(); i > start; i--) {
    auto &entry = log[i - 1];

    // Format timestamp with date
    auto *tm = localtime(&entry.timestamp);
    char buf[128];
    if (tm && tm->tm_year > 100) {
      snprintf(buf, sizeof(buf), "%02d/%02d %02d:%02d:%02d  %s",
               tm->tm_mon + 1, tm->tm_mday,
               tm->tm_hour, tm->tm_min, tm->tm_sec,
               entry.message.c_str());
    } else {
      snprintf(buf, sizeof(buf), "%s", entry.message.c_str());
    }

    lv_obj_t *item = add_list_item(objects.event_log_list, buf);

    // Color-code: red for errors, amber for warnings, default for info
    auto &msg = entry.message;
    uint32_t color = 0x9a9ea6;  // default grey
    if (msg.find("SHUTDOWN") != std::string::npos ||
        msg.find("EMERGENCY") != std::string::npos ||
        msg.find("FAILED") != std::string::npos) {
      color = 0xef4444;  // red
    } else if (msg.find("WARNING") != std::string::npos ||
               msg.find("warning") != std::string::npos ||
               msg.find("STOP mode") != std::string::npos) {
      color = 0xf59e0b;  // amber
    } else if (msg.find("cleared") != std::string::npos ||
               msg.find("started") != std::string::npos ||
               msg.find("Running") != std::string::npos) {
      color = 0x22c55e;  // green
    }
    lv_obj_set_style_text_color(item, lv_color_hex(color), 0);
  }

  if (log.empty()) {
    lv_obj_t *item = add_list_item(objects.event_log_list, "No events");
    lv_obj_set_style_text_color(item, lv_color_hex(COLOR_MUTED), 0);
  }
#endif  // USE_SMARTGEN_HSC941_WEB
}

}  // namespace smartgen_hsc941_display
}  // namespace esphome
