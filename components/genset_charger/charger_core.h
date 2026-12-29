#pragma once

// The sequencer and one ChargerLink per charger, run together: everything the
// component decides, with no ESPHome in it (see tests/host). The component
// feeds it what the entities report and carries out the commands it returns.

#include "charge_sequencer.h"
#include "charger_link.h"

namespace esphome {
namespace genset_charger {

struct CoreChargerIn {
  bool online;
  bool ac_known;  // false when no AC-present input is configured
  bool ac_present;
  bool paused_known;
  bool paused;
  float limit;  // A, NaN = unknown
};

struct CoreIn {
  uint32_t now_ms;
  int engine_state;
  bool on_load;
  bool hub_fresh;
  bool new_poll;
  float frequency;
  bool exercise_unloaded;
  CoreChargerIn chargers[MAX_CHARGERS];
};

struct CoreOut {
  LinkAction actions[MAX_CHARGERS];
  bool responding[MAX_CHARGERS];
  SeqStatus seq_status;
  const char *key;   // machine name of the status shown
  const char *text;  // the same for people
};

class ChargerCore {
 public:
  void configure(const SeqConfig &cfg) {
    this->cfg_ = cfg;
    this->seq_.configure(cfg);
  }
  // What was saved before a restart. set_max NaN = nothing saved.
  void restore(bool hold, float set_max, const SeqPersist &p);

  // The user's controls.
  void user_hold(bool hold);
  void user_limit(float amps);
  void user_step(int delta);

  void request_shed() { this->seq_.request_shed(); }
  // True when no charger can be drawing: each is paused or out of reach. As of the last tick.
  bool is_shed() const { return this->shed_; }

  CoreOut tick(const CoreIn &in);

  bool hold() const { return this->seq_.hold(); }
  bool has_max() const { return this->seq_.has_max(); }
  float set_max() const { return this->seq_.set_max(); }
  float current_limit() const { return this->seq_.current_limit(); }
  SeqPersist persist() const { return this->seq_.persist(); }

 protected:
  SeqConfig cfg_{};
  ChargeSequencer seq_{};
  ChargerLink links_[MAX_CHARGERS]{};
  bool hold_elsewhere_{false};
  bool check_reduced_{false};
  bool shed_{false};
};

}  // namespace genset_charger
}  // namespace esphome
