#pragma once

#include "esphome/core/component.h"
#include "esphome/components/smartgen_hsc941/smartgen_hsc941.h"
#ifdef USE_SMARTGEN_HSC941_WEB
#include "esphome/components/smartgen_hsc941_web/smartgen_hsc941_web.h"
#endif

// EEZ Studio generated UI (files copied flat into component dir)
extern "C" {
#include "ui.h"
#include "screens.h"
#include "vars.h"
#include "actions.h"
}

namespace esphome {
namespace smartgen_hsc941_display {

enum PressureUnit : uint8_t { PRESSURE_KPA = 0, PRESSURE_PSI = 1, PRESSURE_BAR = 2 };
enum VoltageSource : uint8_t { VOLTAGE_SOURCE_AUTO = 0, VOLTAGE_SOURCE_LINE_TO_NEUTRAL = 1, VOLTAGE_SOURCE_LINE_TO_LINE = 2 };

class SmartgenHSC941Display : public Component {
 public:
  void set_hub(smartgen_hsc941::SmartgenHSC941 *hub) { this->hub_ = hub; }
#ifdef USE_SMARTGEN_HSC941_WEB
  void set_web(smartgen_hsc941_web::SmartgenHSC941Web *web) { this->web_ = web; }
#endif
  void set_fuel_sensor(sensor::Sensor *s) { this->fuel_sensor_ = s; }
  void set_fahrenheit(bool f) { this->fahrenheit_ = f; }
  void set_pressure_unit(PressureUnit u) { this->pressure_unit_ = u; }
  void set_clock_24h(bool v) { this->clock_24h_ = v; }
  void set_single_phase(bool v) {
    this->single_phase_ = v;
    this->single_phase_set_ = true;
  }
  void set_voltage_source(VoltageSource s) { this->voltage_source_ = s; }
  void set_voltage_range(int min, int max) {
    this->voltage_min_ = min;
    this->voltage_max_ = max;
  }
  void set_nominal_frequency(int hz) { this->nominal_frequency_ = hz; }

  float get_setup_priority() const override { return setup_priority::LATE; }
  void setup() override;
  void loop() override;
  void dump_config() override;

 protected:
  smartgen_hsc941::SmartgenHSC941 *hub_{nullptr};
#ifdef USE_SMARTGEN_HSC941_WEB
  smartgen_hsc941_web::SmartgenHSC941Web *web_{nullptr};
#endif
  sensor::Sensor *fuel_sensor_{nullptr};

  // Options
  bool fahrenheit_{false};
  PressureUnit pressure_unit_{PRESSURE_KPA};
  bool clock_24h_{false};
  bool single_phase_{true};
  bool single_phase_set_{false};
  VoltageSource voltage_source_{VOLTAGE_SOURCE_AUTO};
  int voltage_min_{200};
  int voltage_max_{280};
  int nominal_frequency_{60};

  bool is_single_phase_() const;

  // Update LVGL widgets from hub sensor data
  void update_gauges_();
  void update_engine_data_();
  void update_power_tab_();
  void update_alarms_();
  void update_status_bar_();
  void update_status_sentence_();
  void update_event_log_();

  // Shows a sensor value on a label, or "--" when offline / no reading
  void show_(lv_obj_t *label, sensor::Sensor *s, const char *fmt, float scale = 1.0f, float offset = 0.0f);

  // True while the hub has current data; refreshed at the top of each update
  bool live_{false};

  // Colours the widgets had when the UI was built, restored for "normal"
  lv_color_t arc_normal_voltage_{};
  lv_color_t arc_normal_hz_{};
  lv_color_t arc_normal_load_{};
  lv_color_t arc_normal_fuel_{};
  lv_color_t text_normal_water_{};
  lv_color_t text_normal_oil_{};
  lv_color_t text_normal_battery_{};

  // Track previous state to avoid unnecessary redraws
  uint32_t last_update_ms_{0};
  static const uint32_t UPDATE_INTERVAL_MS = 1000;
  bool alarms_drawn_{false};
  bool prev_alarm_live_{false};
  uint8_t prev_alarm_coils_[smartgen_hsc941::SmartgenHSC941::COIL_SNAPSHOT_SIZE]{};
  int prev_fuel_range_{-1};
  bool event_log_drawn_{false};
  uint32_t prev_event_generation_{0};
};

}  // namespace smartgen_hsc941_display
}  // namespace esphome
