#include "charger_core.h"

#include <cmath>

namespace esphome {
namespace genset_charger {

void ChargerCore::restore(bool hold, float set_max, const SeqPersist &p) {
  if (!std::isnan(set_max))
    this->seq_.set_max(set_max, false);
  this->seq_.set_hold(hold, true);
  this->seq_.restore(p);
  // A run was in progress: the chargers may still be cut back from a sag.
  this->check_reduced_ = p.active != 0 && !std::isnan(set_max);
}

void ChargerCore::user_hold(bool hold) {
  this->hold_elsewhere_ = false;
  this->seq_.set_hold(hold);
}

void ChargerCore::user_limit(float amps) {
  if (std::isnan(amps))
    return;
  this->seq_.set_max(amps);
}

void ChargerCore::user_step(int delta) {
  if (!this->seq_.has_max())
    return;  // nothing known to step from yet
  this->seq_.set_max(step_limit(this->seq_.set_max(), delta, this->cfg_.min_current, this->cfg_.max_current));
}

CoreOut ChargerCore::tick(const CoreIn &in) {
  const uint8_t n = this->cfg_.count;
  CoreOut out{};

  // 1. Changes somebody else made, seen on the last tick. On house power the
  //    panel does not act on them; around a generator run a pause made
  //    elsewhere is a hold, and a release made elsewhere ends one.
  for (uint8_t i = 0; i < n; i++) {
    for (;;) {
      const Outside o = this->links_[i].take_outside(nullptr);
      if (o == Outside::NONE)
        break;
      if (o == Outside::PAUSED && this->seq_.in_control() && !this->seq_.hold()) {
        this->seq_.set_hold(true);
        this->hold_elsewhere_ = true;
      } else if (o == Outside::RELEASED && this->seq_.hold()) {
        this->seq_.set_hold(false, !this->seq_.in_control());
        this->hold_elsewhere_ = false;
      }
    }
  }

  // 2. The set maximum follows what the chargers report (set on their own
  //    panel, from Home Assistant, or before this panel ever ran), unless a
  //    limit of ours is on its way or a sag has them cut back. The lower one
  //    is taken. Nothing is sent: the chargers keep what they were given.
  float lowest = NAN;
  bool limit_pending = this->seq_.limit_pending();
  for (uint8_t i = 0; i < n; i++) {
    const CoreChargerIn &c = in.chargers[i];
    if (this->links_[i].limit_pending())
      limit_pending = true;
    if (c.online && !std::isnan(c.limit) && (std::isnan(lowest) || c.limit < lowest))
      lowest = c.limit;
  }
  if (!std::isnan(lowest) && !limit_pending) {
    if (this->check_reduced_) {
      this->check_reduced_ = false;
      this->seq_.resume_reduced(lowest);
    }
    const bool reduced = this->seq_.has_max() && this->seq_.current_limit() < this->seq_.set_max();
    if (!reduced && (!this->seq_.has_max() || std::round(lowest) != this->seq_.set_max()))
      this->seq_.set_max(lowest, false);
  }

  // 3. The rule.
  SeqIn si{};
  si.now_ms = in.now_ms;
  si.engine_state = in.engine_state;
  si.on_load = in.on_load;
  si.hub_fresh = in.hub_fresh;
  si.new_poll = in.new_poll;
  si.frequency = in.frequency;
  si.exercise_unloaded = in.exercise_unloaded;
  bool any_online = false, any_ac = false, shed = true;
  for (uint8_t i = 0; i < n; i++) {
    const CoreChargerIn &c = in.chargers[i];
    const bool has_ac = !c.ac_known || c.ac_present;
    si.chargers[i].usable = c.online && c.paused_known && has_ac;
    si.chargers[i].paused = c.paused;
    if (c.online) {
      any_online = true;
      if (has_ac) any_ac = true;
      if (!(c.paused_known && c.paused)) shed = false;
    }
  }
  const SeqOut so = this->seq_.tick(si);
  this->shed_ = shed;

  // 4. Tell the chargers, and listen for their answers.
  bool any_silent = false;
  for (uint8_t i = 0; i < n; i++) {
    const CoreChargerIn &c = in.chargers[i];
    if (so.pause[i] == Want::PAUSE) this->links_[i].want_pause(true);
    if (so.pause[i] == Want::RUN) this->links_[i].want_pause(false);
    if (!std::isnan(so.limit)) this->links_[i].want_limit(so.limit);
    out.actions[i] = this->links_[i].tick(in.now_ms, {c.online, c.paused_known, c.paused, c.limit});
    out.responding[i] = this->links_[i].responding();
    if (c.online && !out.responding[i]) any_silent = true;
  }

  out.seq_status = so.status;
  out.key = status_key(so.status, !any_online, any_silent, any_online && !any_ac);
  if (!any_online)
    out.text = "Charger offline";
  else if (any_silent)
    out.text = "Charger not responding";
  else if (!any_ac)
    out.text = "No AC at charger";
  else if (so.status == SeqStatus::HELD && this->hold_elsewhere_)
    out.text = "Held, set elsewhere";
  else
    out.text = ChargeSequencer::status_text(so.status);
  return out;
}

}  // namespace genset_charger
}  // namespace esphome
