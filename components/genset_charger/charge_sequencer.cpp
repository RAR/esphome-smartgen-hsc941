#include "charge_sequencer.h"

#include <cmath>

namespace esphome {
namespace genset_charger {

const char *ChargeSequencer::status_text(SeqStatus s) {
  switch (s) {
    case SeqStatus::HOUSE: return "On house power";
    case SeqStatus::PAUSED_FOR_TRANSFER: return "Paused for transfer";
    case SeqStatus::STARTING: return "Starting";
    case SeqStatus::CHARGING: return "Charging on generator";
    case SeqStatus::REDUCED: return "Reduced (low frequency)";
    case SeqStatus::HELD: return "Held by you";
    case SeqStatus::LINK_LOST: return "Generator link lost";
  }
  return "";
}

void ChargeSequencer::restore(const SeqPersist &p) {
  if (!p.active)
    return;
  // Mid-run restart: stay paused until the controller says where we are.
  this->phase_ = Phase::PRE;
  this->mask_ = p.was_charging_mask;
  this->pre_valid_ = false;
  this->state_ = -1;
  this->on_load_ = false;
  this->restored_ = true;
}

void ChargeSequencer::set_hold(bool hold, bool quiet) {
  if (hold == this->hold_)
    return;
  this->hold_ = hold;
  this->hold_edge_ = quiet ? 0 : hold ? 1 : -1;
  this->release_all_ = !hold && !quiet;
  if (!hold)
    this->need_restart_ = true;
}

float step_limit(float current, int delta, float min_a, float max_a) {
  float v = std::round(current) + (float) delta;
  if (v < min_a) v = min_a;
  if (v > max_a) v = max_a;
  return v;
}

const char *status_key(SeqStatus s, bool all_offline, bool any_no_response, bool no_ac) {
  if (all_offline) return "offline";
  if (any_no_response) return "no_response";
  if (no_ac) return "no_ac";
  switch (s) {
    case SeqStatus::HOUSE: return "house";
    case SeqStatus::PAUSED_FOR_TRANSFER: return "transfer";
    case SeqStatus::STARTING: return "starting";
    case SeqStatus::CHARGING: return "charging";
    case SeqStatus::REDUCED: return "reduced";
    case SeqStatus::HELD: return "held";
    case SeqStatus::LINK_LOST: return "link_lost";
  }
  return "house";
}

void ChargeSequencer::resume_reduced(float amps) {
  if (!this->have_max_ || std::isnan(amps) || amps >= this->set_max_)
    return;
  this->cur_ = amps < this->cfg_.min_current ? this->cfg_.min_current : std::round(amps);
}

void ChargeSequencer::set_max(float amps, bool emit) {
  if (std::isnan(amps))
    return;
  float v = std::round(amps);
  if (v < this->cfg_.min_current) v = this->cfg_.min_current;
  if (v > this->cfg_.max_current) v = this->cfg_.max_current;
  const bool reduced = this->have_max_ && this->cur_ < this->set_max_;
  this->set_max_ = v;
  this->cur_ = (reduced && this->cur_ < v) ? this->cur_ : v;
  this->have_max_ = true;
  if (emit)
    this->emit_limit_ = true;
}

void ChargeSequencer::record_(const SeqIn &in) {
  this->mask_ = 0;
  this->unseen_ = 0;
  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    if (!in.chargers[i].usable)
      this->unseen_ |= uint8_t(1u << i);
    else if (!in.chargers[i].paused)
      this->mask_ |= uint8_t(1u << i);
  }
}

void ChargeSequencer::to_house_(const SeqIn &in, SeqOut &out) {
  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    const bool was_charging = (this->mask_ >> i) & 1;
    out.pause[i] = (was_charging && in.chargers[i].usable && !this->hold_) ? Want::RUN : Want::LEAVE;
  }
  if (this->have_max_ && this->cur_ < this->set_max_) {
    this->cur_ = this->set_max_;
    this->emit_limit_ = true;
  }
  this->phase_ = Phase::HOUSE;
  this->mask_ = 0;
  this->unseen_ = 0;
  this->release_all_ = false;
  this->shed_ = false;
  this->off_valid_ = false;
  this->pre_valid_ = false;
  this->hold_edge_ = 0;
  this->recover_valid_ = false;
  out.status = this->hold_ ? SeqStatus::HELD : SeqStatus::HOUSE;
}

SeqOut ChargeSequencer::tick(const SeqIn &in) {
  SeqOut out;
  for (auto &p : out.pause) p = Want::LEAVE;
  out.limit = NAN;
  out.status = SeqStatus::HOUSE;
  const uint32_t now = in.now_ms;
  const uint8_t n = this->cfg_.count;

  // The controller, as last seen fresh.
  if (in.hub_fresh) {
    this->stale_ = false;
    this->state_ = in.engine_state;
    this->on_load_ = in.on_load;
  } else if (!this->stale_) {
    this->stale_ = true;
    this->stale_since_ = now;
  }
  const bool link_lost = this->stale_ && (now - this->stale_since_) >= this->cfg_.link_loss_ms;
  const bool freq_known = in.hub_fresh && !std::isnan(in.frequency);
  if (in.new_poll && freq_known) {
    if (in.frequency < this->cfg_.sag_hz) {
      if (this->sag_polls_ < 250) this->sag_polls_++;
    } else {
      this->sag_polls_ = 0;
    }
  }

  bool done = false;  // this tick's pause outputs are final

  if (this->restored_) {
    // A run was in progress before the restart. Until the controller says
    // whether it still is, nothing is sent; and if it is over, the chargers
    // stay as they are: who paused them since cannot be known.
    if (this->state_ < 0) {
      out.status = link_lost ? SeqStatus::LINK_LOST : SeqStatus::PAUSED_FOR_TRANSFER;
      return out;
    }
    this->restored_ = false;
    if (!this->on_load_ && (this->state_ == ENGINE_STANDBY || this->state_ >= ENGINE_COOLING))
      this->mask_ = 0;
  }

  if (this->phase_ != Phase::HOUSE) {
    for (uint8_t i = 0; i < n; i++) {
      const uint8_t bit = uint8_t(1u << i);
      if (!in.chargers[i].usable)
        continue;
      // A charger that was dark when the run began (no AC until the generator
      // fed it) and comes up charging takes its turn like the others.
      if (this->unseen_ & bit) {
        this->unseen_ &= uint8_t(~bit);
        if (!in.chargers[i].paused)
          this->mask_ |= bit;
      }
      // A hold released by the user releases every charger, as on house power.
      if (this->release_all_)
        this->mask_ |= bit;
    }
  }
  this->release_all_ = false;

  if (this->phase_ == Phase::HOUSE) {
    const bool shed = this->shed_req_;
    this->shed_req_ = false;
    if (shed && this->state_ > ENGINE_STANDBY) {
      // A panel command is about to move the load onto the generator.
      this->record_(in);
      this->phase_ = Phase::PRE;
      this->pre_valid_ = false;
    } else if ((this->state_ == ENGINE_WARMING_UP || this->state_ == ENGINE_WAIT_ON_LOAD) && !in.exercise_unloaded) {
      // The controller will close the switch itself.
      this->record_(in);
      this->phase_ = Phase::PRE;
      this->pre_valid_ = false;
    } else if (this->state_ == ENGINE_RUNNING && this->on_load_ && !this->stale_) {
      // Already on the generator and nobody paused anything (keypad).
      this->record_(in);
      this->phase_ = Phase::GEN;
      this->reset_stagger_();
      this->need_restart_ = false;
      this->shed_ = false;
      this->off_valid_ = false;
    } else {
      for (uint8_t i = 0; i < n; i++) {
        if (!in.chargers[i].usable)
          continue;
        if (this->hold_edge_ > 0) out.pause[i] = Want::PAUSE;
        if (this->hold_edge_ < 0) out.pause[i] = Want::RUN;
      }
      this->hold_edge_ = 0;
      out.status = this->hold_ ? SeqStatus::HELD : SeqStatus::HOUSE;
      done = true;
    }
  }

  if (!done && this->phase_ == Phase::PRE) {
    this->shed_req_ = false;  // already paused
    if (this->state_ == ENGINE_RUNNING && this->on_load_) {
      this->phase_ = Phase::GEN;
      this->reset_stagger_();
      this->need_restart_ = false;
      this->shed_ = false;
      this->off_valid_ = false;
    } else if (!this->on_load_ && (this->state_ == ENGINE_STANDBY || this->state_ >= ENGINE_COOLING)) {
      this->to_house_(in, out);
      done = true;
    } else {
      if (this->state_ == ENGINE_RUNNING) {
        if (!this->pre_valid_) {
          this->pre_valid_ = true;
          this->pre_since_ = now;
        }
        if ((now - this->pre_since_) >= this->cfg_.no_transfer_ms) {
          // Running, but nobody put it on load: back to the house.
          this->to_house_(in, out);
          done = true;
        }
      } else {
        this->pre_valid_ = false;
      }
      if (!done) {
        for (uint8_t i = 0; i < n; i++) {
          if (in.chargers[i].usable && (this->hold_ || ((this->mask_ >> i) & 1)))
            out.pause[i] = Want::PAUSE;
        }
        out.status = this->hold_ ? SeqStatus::HELD : link_lost ? SeqStatus::LINK_LOST : SeqStatus::PAUSED_FOR_TRANSFER;
        done = true;
      }
    }
  }

  if (!done && this->phase_ == Phase::GEN) {
    if (this->shed_req_) {
      this->shed_req_ = false;
      this->shed_ = true;
      this->shed_since_ = now;
    }
    if (!this->on_load_) {
      if (this->state_ == ENGINE_STANDBY || this->state_ >= ENGINE_COOLING) {
        this->to_house_(in, out);
        done = true;
      } else {
        // Still running: a bounce, or the switch was opened with the engine left on.
        if (!this->off_valid_) {
          this->off_valid_ = true;
          this->off_since_ = now;
        }
        if ((now - this->off_since_) >= this->cfg_.no_transfer_ms) {
          this->to_house_(in, out);
          done = true;
        }
      }
    } else {
      this->off_valid_ = false;
    }
    if (!done && this->shed_ && this->on_load_ && this->state_ == ENGINE_RUNNING &&
        (now - this->shed_since_) >= this->cfg_.no_transfer_ms) {
      // The command that asked for the shed changed nothing: carry on charging.
      this->shed_ = false;
      this->need_restart_ = true;
    }
  }

  if (!done && this->phase_ == Phase::GEN) {
    const bool want = this->state_ == ENGINE_RUNNING && !this->hold_ && !this->shed_ && !link_lost;
    if (!want) {
      for (uint8_t i = 0; i < n; i++) {
        if (in.chargers[i].usable && (this->hold_ || ((this->mask_ >> i) & 1)))
          out.pause[i] = Want::PAUSE;
      }
      this->need_restart_ = true;
      this->recover_valid_ = false;
      out.status = this->hold_ ? SeqStatus::HELD : link_lost ? SeqStatus::LINK_LOST : SeqStatus::PAUSED_FOR_TRANSFER;
    } else {
      if (this->need_restart_) {
        this->reset_stagger_();
        this->need_restart_ = false;
      }
      // Frequency: step down on a sag, back up after a steady recovery.
      const bool low = freq_known && in.frequency < this->cfg_.sag_hz;
      if (this->have_max_) {
        float step = std::round(0.2f * this->set_max_);
        if (step < 1) step = 1;
        const bool can_change = !this->limit_changed_ || (now - this->last_limit_ms_) >= this->cfg_.limit_interval_ms;
        if (this->sag_polls_ >= 2 && this->released_ != 0 && can_change && this->cur_ > this->cfg_.min_current) {
          this->cur_ -= step;
          if (this->cur_ < this->cfg_.min_current) this->cur_ = this->cfg_.min_current;
          this->emit_limit_ = true;
          this->limit_changed_ = true;
          this->last_limit_ms_ = now;
          this->recover_valid_ = false;
        }
        if (freq_known && in.frequency > this->cfg_.recover_hz) {
          if (!this->recover_valid_) {
            this->recover_valid_ = true;
            this->recover_since_ = now;
          }
          if (this->cur_ < this->set_max_ && (now - this->recover_since_) >= this->cfg_.recover_ms && can_change) {
            this->cur_ += step;
            if (this->cur_ > this->set_max_) this->cur_ = this->set_max_;
            this->emit_limit_ = true;
            this->limit_changed_ = true;
            this->last_limit_ms_ = now;
            this->recover_since_ = now;
          }
        } else if (freq_known) {
          this->recover_valid_ = false;
        }
      }
      const bool reduced = this->have_max_ && this->cur_ < this->set_max_;

      // Release in order, one charger at a time.
      bool released_now = false;
      uint8_t eligible = 0, running = 0;
      for (uint8_t i = 0; i < n; i++) {
        if (!in.chargers[i].usable || !((this->mask_ >> i) & 1))
          continue;
        eligible++;
        const uint8_t bit = uint8_t(1u << i);
        if (this->released_ & bit) {
          out.pause[i] = Want::RUN;
          running++;
        } else if (!released_now && !this->stale_ &&
                   (!this->stagger_started_ ||
                    ((now - this->last_release_) >= this->cfg_.stagger_ms && !low && !reduced))) {
          this->released_ |= bit;
          this->stagger_started_ = true;
          this->last_release_ = now;
          released_now = true;
          out.pause[i] = Want::RUN;
          running++;
        } else {
          out.pause[i] = Want::PAUSE;
        }
      }
      out.status = reduced ? SeqStatus::REDUCED : running < eligible ? SeqStatus::STARTING : SeqStatus::CHARGING;
    }
  }

  if (this->emit_limit_) {
    this->emit_limit_ = false;
    out.limit = this->cur_;
  }
  return out;
}

}  // namespace genset_charger
}  // namespace esphome
