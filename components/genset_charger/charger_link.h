#pragma once

// One charger's command tracking: what was asked of it, whether it has
// answered, and whether someone else changed it. Plain C++ (see tests/host).
//
// The charger is told things over a link that can lose them (MQTT, then
// Modbus behind a bridge), so a command counts only once the charger reports
// the value back. A reported value that changes while nothing is outstanding
// is somebody else's doing, and is handed up as an "outside" change.

#include <cstdint>

namespace esphome {
namespace genset_charger {

struct LinkReport {
  bool online;
  bool paused_known;
  bool paused;
  float limit;  // A, NaN = unknown
};

struct LinkAction {
  bool send_pause;
  bool pause_value;
  bool send_limit;
  float limit_value;
};

enum class Outside : uint8_t { NONE, PAUSED, RELEASED, LIMIT };

class ChargerLink {
 public:
  static const uint32_t RETRY_MS = 5000;        // unanswered: send again
  static const uint8_t FAST_SENDS = 4;          // first send plus three retries
  static const uint32_t SLOW_RETRY_MS = 30000;  // after that
  static const uint32_t MIN_GAP_MS = 1000;      // between sends of one setting
  static const uint32_t SETTLE_MS = 5000;       // after a reversed command, changes are late answers to us

  // Ask for a state. Asking again for a state the charger has left sends it again.
  void want_pause(bool paused) { this->want_(this->pause_, paused ? 1.0f : 0.0f); }
  void want_limit(float amps);
  // Stop asking. A command still unanswered is seen through.
  void clear_wants() {}

  LinkAction tick(uint32_t now_ms, const LinkReport &r);
  // An outside change seen since the last call; *limit is set for LIMIT.
  Outside take_outside(float *limit);
  // False once a command has gone unanswered through all the quick retries.
  bool responding() const { return !this->pause_.silent && !this->limit_.silent; }
  // A limit has been asked for and not yet reported back.
  bool limit_pending() const { return this->limit_.pending; }

 protected:
  struct Field {
    bool want_valid{false};
    float want{0};
    bool pending{false};
    uint8_t sends{0};
    bool sent_ever{false};
    uint32_t last_send{0};
    bool have_prev{false};
    float prev{0};
    bool silent{false};
    bool reversed{false};  // want changed while the last command was unanswered
    bool settling{false};  // answers to both commands may still be on their way
  };
  void want_(Field &f, float v);
  // Returns true when the value changed with nothing outstanding.
  bool observe_(Field &f, bool known, float v, uint32_t now);
  bool due_(Field &f, uint32_t now);

  Field pause_{}, limit_{};
  bool outside_pause_{false};
  bool outside_paused_value_{false};
  bool outside_limit_{false};
};

}  // namespace genset_charger
}  // namespace esphome
