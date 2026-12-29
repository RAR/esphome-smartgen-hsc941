#pragma once

// The rule that decides when each charger may load the generator. Plain C++
// with no ESPHome includes, so tests/host can drive it.
//
// The chargers are fed through a transfer switch: from the house, or from the
// generator when the HSC941 reports "generator on load". On house power the
// sequencer leaves them alone. Around a generator run it pauses them before
// the switch moves, releases them one after another once the set is running
// on load, steps the current down while the frequency sags, and afterwards
// puts each charger back in the pause state it was found in.

#include <cstdint>

namespace esphome {
namespace genset_charger {

static const uint8_t MAX_CHARGERS = 4;

// Engine running status of the HSC941 (protocol Table 14).
static const int ENGINE_STANDBY = 0;
static const int ENGINE_WARMING_UP = 7;
static const int ENGINE_WAIT_ON_LOAD = 8;
static const int ENGINE_RUNNING = 9;
static const int ENGINE_COOLING = 10;

struct SeqConfig {
  uint8_t count{0};
  float min_current{5}, max_current{100};
  float sag_hz{58.5f}, recover_hz{59.5f};
  uint32_t stagger_ms{45000}, no_transfer_ms{60000}, recover_ms{60000};
  uint32_t limit_interval_ms{30000}, link_loss_ms{30000};
};

struct ChargerIn {
  bool usable;  // reachable, has AC, and its pause state is known
  bool paused;
};

struct SeqIn {
  uint32_t now_ms;
  int engine_state;  // -1 unknown
  bool on_load;
  bool hub_fresh;
  bool new_poll;  // true on the tick after each hub poll
  float frequency;  // NaN unknown
  bool exercise_unloaded;  // exercise run without load transfer
  ChargerIn chargers[MAX_CHARGERS];
};

enum class Want : uint8_t { LEAVE, PAUSE, RUN };

enum class SeqStatus : uint8_t { HOUSE, PAUSED_FOR_TRANSFER, STARTING, CHARGING, REDUCED, HELD, LINK_LOST };

struct SeqOut {
  Want pause[MAX_CHARGERS];
  float limit;  // A per charger to command now, NaN = leave alone
  SeqStatus status;
};

// What must survive a panel restart in the middle of a generator run.
struct SeqPersist {
  uint8_t active;
  uint8_t was_charging_mask;
};

class ChargeSequencer {
 public:
  void configure(const SeqConfig &cfg) { this->cfg_ = cfg; }
  void restore(const SeqPersist &p);
  SeqPersist persist() const { return {uint8_t(this->phase_ != Phase::HOUSE), this->mask_}; }

  // The user's hold. On the generator it is enforced on every tick; on house
  // power it pauses once and releases once, and is otherwise only remembered.
  // quiet: only remember it (a hold restored after a restart, or one dropped
  // because the chargers were released somewhere else).
  void set_hold(bool hold, bool quiet = false);
  bool hold() const { return this->hold_; }

  // The user's maximum, A per charger: clamped, whole amps. Commanded once.
  // emit = false only remembers it (a value read from the chargers).
  void set_max(float amps, bool emit = true);
  float set_max() const { return this->set_max_; }
  bool has_max() const { return this->have_max_; }
  // True while a limit is waiting to be output by the next tick.
  bool limit_pending() const { return this->emit_limit_; }
  // After a restart in the middle of a sag: the chargers are still cut to this.
  void resume_reduced(float amps);
  // What the chargers are limited to right now (lower than set_max() during a sag).
  float current_limit() const { return this->cur_; }

  // A command that moves the load is waiting for the chargers to be paused.
  void request_shed() { this->shed_req_ = true; }

  SeqOut tick(const SeqIn &in);

  static const char *status_text(SeqStatus s);
  // False after a restart until the controller has been heard: the saved run may be long over.
  bool in_control() const { return this->phase_ != Phase::HOUSE && !this->restored_; }

 protected:
  enum class Phase : uint8_t { HOUSE, PRE, GEN };

  void record_(const SeqIn &in);
  void to_house_(const SeqIn &in, SeqOut &out);
  void reset_stagger_() {
    this->released_ = 0;
    this->stagger_started_ = false;
  }

  SeqConfig cfg_{};
  Phase phase_{Phase::HOUSE};
  uint8_t mask_{0};  // chargers that were charging when the run began
  uint8_t unseen_{0};  // chargers that could not be read when the run began
  bool release_all_{false};  // the user released a hold: every charger may run
  bool restored_{false};  // run taken over from before a restart, controller not heard yet

  bool hold_{false};
  int8_t hold_edge_{0};  // +1 just set, -1 just released (acted on in HOUSE)
  float set_max_{0};
  bool have_max_{false};
  float cur_{0};
  bool emit_limit_{false};
  bool shed_req_{false};

  // Last fresh view of the controller
  int state_{-1};
  bool on_load_{false};
  bool stale_{false};
  uint32_t stale_since_{0};

  // PRE: time in Running without a transfer
  bool pre_valid_{false};
  uint32_t pre_since_{0};
  // GEN
  bool shed_{false};
  uint32_t shed_since_{0};
  bool off_valid_{false};
  uint32_t off_since_{0};
  bool need_restart_{false};
  uint8_t released_{0};
  bool stagger_started_{false};
  uint32_t last_release_{0};
  // Frequency
  uint8_t sag_polls_{0};
  bool recover_valid_{false};
  uint32_t recover_since_{0};
  bool limit_changed_{false};
  uint32_t last_limit_ms_{0};
};

// Whole amps, inside the limits.
float step_limit(float current, int delta, float min_a, float max_a);

// Key for the status the user sees. The charger-side problems come first:
// they say why the sequencer's own state cannot be trusted or acted on.
const char *status_key(SeqStatus s, bool all_offline, bool any_no_response, bool no_ac);

}  // namespace genset_charger
}  // namespace esphome
