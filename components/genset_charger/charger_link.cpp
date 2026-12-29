#include "charger_link.h"

#include <cmath>

namespace esphome {
namespace genset_charger {

void ChargerLink::want_(Field &f, float v) {
  if (!f.want_valid || f.want != v) {
    // The charger may still report the state from before the unanswered
    // command; that must not pass for the answer to this one.
    f.reversed = f.pending && f.sends > 0;
    if (f.reversed)
      f.settling = true;
    f.want_valid = true;
    f.want = v;
    f.pending = true;
    f.sends = 0;
    f.silent = false;
  } else if (!f.pending && f.have_prev && f.prev != v) {
    // Confirmed earlier, but the charger has since left that state.
    f.pending = true;
    f.sends = 0;
  }
}

void ChargerLink::want_limit(float amps) {
  if (std::isnan(amps))
    return;
  this->want_(this->limit_, std::round(amps));
}

bool ChargerLink::observe_(Field &f, bool known, float v, uint32_t now) {
  if (!known)
    return false;
  bool outside = false;
  if (f.have_prev && v != f.prev && !f.pending) {
    if (f.settling && (now - f.last_send) >= SETTLE_MS)
      f.settling = false;
    if (f.settling) {
      // Answers to our own recent commands arriving late, not somebody else.
      if (v != f.want) {
        f.pending = true;
        f.sends = 0;
      }
    } else {
      outside = true;
    }
  }
  f.prev = v;
  f.have_prev = true;
  if (f.pending && v == f.want && !(f.reversed && f.sends == 0)) {
    f.pending = false;
    f.sends = 0;
    f.silent = false;
    f.reversed = false;
  }
  return outside;
}

bool ChargerLink::due_(Field &f, uint32_t now) {
  if (!f.pending)
    return false;
  const uint32_t since = now - f.last_send;
  if (f.sends >= FAST_SENDS && since >= RETRY_MS)
    f.silent = true;
  bool send;
  if (f.sends == 0)
    send = !f.sent_ever || since >= MIN_GAP_MS;
  else if (f.sends < FAST_SENDS)
    send = since >= RETRY_MS;
  else
    send = since >= SLOW_RETRY_MS;
  if (send) {
    if (f.sends < 255) f.sends++;
    f.sent_ever = true;
    f.last_send = now;
  }
  return send;
}

LinkAction ChargerLink::tick(uint32_t now_ms, const LinkReport &r) {
  LinkAction a{false, false, false, 0};
  if (!r.online) {
    // Whatever it reports when it is back is a new baseline, not a change.
    this->pause_.have_prev = false;
    this->limit_.have_prev = false;
    return a;
  }
  if (this->observe_(this->pause_, r.paused_known, r.paused ? 1.0f : 0.0f, now_ms)) {
    this->outside_pause_ = true;
    this->outside_paused_value_ = r.paused;
  }
  const bool limit_known = !std::isnan(r.limit);
  if (this->observe_(this->limit_, limit_known, limit_known ? std::round(r.limit) : 0.0f, now_ms))
    this->outside_limit_ = true;

  if (this->due_(this->pause_, now_ms)) {
    a.send_pause = true;
    a.pause_value = this->pause_.want != 0.0f;
  }
  if (this->due_(this->limit_, now_ms)) {
    a.send_limit = true;
    a.limit_value = this->limit_.want;
  }
  return a;
}

Outside ChargerLink::take_outside(float *limit) {
  if (this->outside_pause_) {
    this->outside_pause_ = false;
    return this->outside_paused_value_ ? Outside::PAUSED : Outside::RELEASED;
  }
  if (this->outside_limit_) {
    this->outside_limit_ = false;
    if (limit != nullptr)
      *limit = this->limit_.prev;
    return Outside::LIMIT;
  }
  return Outside::NONE;
}

}  // namespace genset_charger
}  // namespace esphome
