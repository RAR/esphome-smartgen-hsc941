#pragma once

// Battery chargers fed through the generator's transfer switch: shown,
// controlled, and sequenced around generator runs. The decisions are made by
// ChargerCore (plain C++, host-tested); this class reads the ESPHome entities
// it is given, carries out the core's commands, and remembers what must
// survive a restart. It knows nothing about how the chargers are reached.

#include <atomic>
#include <string>

#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/smartgen_hsc941/smartgen_hsc941.h"

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "charger_core.h"

namespace esphome {
namespace genset_charger {

class GensetCharger : public Component, public smartgen_hsc941::LoadController, public smartgen_hsc941::BusCompanion {
 public:
  void set_hub(smartgen_hsc941::SmartgenHSC941 *hub) { this->hub_ = hub; }
  void set_sag_frequency(float hz) { this->cfg_.sag_hz = hz; }
  void set_recover_frequency(float hz) { this->cfg_.recover_hz = hz; }
  void set_current_range(float min_a, float max_a) {
    this->cfg_.min_current = min_a;
    this->cfg_.max_current = max_a;
  }
  void set_stagger_time(uint32_t ms) { this->cfg_.stagger_ms = ms; }
  void set_link_loss_timeout(uint32_t ms) { this->cfg_.link_loss_ms = ms; }

  // Opens a charger slot; the set_last_*() calls that follow fill in its optional parts.
  void add_charger(const char *name, switch_::Switch *pause, number::Number *limit, binary_sensor::BinarySensor *online);
  void set_last_ac_present(binary_sensor::BinarySensor *s) { this->last_().ac_present = s; }
  void set_last_state(text_sensor::TextSensor *s) { this->last_().state = s; }
  void set_last_hold_reason(text_sensor::TextSensor *s) { this->last_().hold_reason = s; }
  void set_last_error(text_sensor::TextSensor *s) { this->last_().error = s; }
  void set_last_output_power(sensor::Sensor *s) { this->last_().output_power = s; }
  void set_last_output_current(sensor::Sensor *s) { this->last_().output_current = s; }
  void set_last_battery_voltage(sensor::Sensor *s) { this->last_().battery_voltage = s; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // LoadController (any task; none of these block)
  void request_shed() override { this->shed_request_.store(true); }
  bool is_shed() override { return this->shed_.load(); }
  void set_hold(bool hold) override { this->hold_request_.store(hold ? 1 : 0); }
  void set_limit(float amps) override;
  bool get_view(smartgen_hsc941::LoadView *out) override;

  // BusCompanion. Nothing of ours is on the Modbus bus: the poll is only the clock for "a new reading".
  void poll_bus(smartgen_hsc941::SmartgenHSC941 *hub, smartgen_hsc941::LinkError hub_error, int engine_state) override {
    this->new_poll_.store(true);
  }
  void append_status_json(std::string &out) override;

 protected:
  struct Charger {
    const char *name{""};
    switch_::Switch *pause{nullptr};
    number::Number *limit{nullptr};
    binary_sensor::BinarySensor *online{nullptr};
    binary_sensor::BinarySensor *ac_present{nullptr};
    text_sensor::TextSensor *state{nullptr};
    text_sensor::TextSensor *hold_reason{nullptr};
    text_sensor::TextSensor *error{nullptr};
    sensor::Sensor *output_power{nullptr};
    sensor::Sensor *output_current{nullptr};
    sensor::Sensor *battery_voltage{nullptr};
    bool paused_known{false};  // the switch has reported a state at least once
  };
  Charger &last_() { return this->chargers_[this->cfg_.count ? this->cfg_.count - 1 : 0]; }

  // What is kept across a restart.
  struct Saved {
    uint8_t magic;
    uint8_t hold;
    uint8_t active;
    uint8_t was_charging_mask;
    float set_max;  // NaN = not known yet
  } __attribute__((packed));
  static const uint8_t SAVED_MAGIC = 0xC1;
  void save_if_changed_();
  void build_json_(const CoreIn &in, const CoreOut &out);

  smartgen_hsc941::SmartgenHSC941 *hub_{nullptr};
  SeqConfig cfg_{};
  Charger chargers_[MAX_CHARGERS]{};
  ChargerCore core_{};

  std::atomic<bool> shed_request_{false};
  std::atomic<bool> shed_{false};
  std::atomic<bool> new_poll_{false};
  std::atomic<int> hold_request_{-1};       // -1 none, 0 release, 1 hold
  std::atomic<float> limit_request_{NAN};   // NaN none

  uint32_t last_tick_{0};
  ESPPreferenceObject pref_;
  Saved saved_{};
  const char *last_key_{""};

  // Built on the main loop, read by the HTTP task.
  SemaphoreHandle_t json_mutex_{nullptr};
  std::string json_;
  // For the touch panel; main loop only.
  smartgen_hsc941::LoadView view_{};
  bool have_view_{false};
};

}  // namespace genset_charger
}  // namespace esphome
