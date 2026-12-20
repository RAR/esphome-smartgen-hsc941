#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/smartgen_hsc941/smartgen_hsc941.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace esphome {
namespace speeduino_modbus {

// Readings decoded from the module's register block. The register numbers and
// scaling live in SENSOR_DEFS in the .cpp, in this order.
enum SensorId : uint8_t {
  SENSOR_RPM = 0,
  SENSOR_MAP,
  SENSOR_BAROMETER,
  SENSOR_COOLANT_TEMPERATURE,
  SENSOR_MODULE_TEMPERATURE,
  SENSOR_BATTERY_VOLTAGE,
  SENSOR_IGNITION_ADVANCE,
  SENSOR_DWELL,
  SENSOR_SYNC_LOSS_COUNT,
  SENSOR_LOOPS_PER_SECOND,
  SENSOR_FREE_RAM,
  SENSOR_UPTIME,
  SENSOR_ENGINE_RUN_TIME,
  SENSOR_BUS_FRAMES,
  SENSOR_BUS_REPLIES,
  SENSOR_BUS_EXCEPTIONS,
  SENSOR_COUNT,
};

// Status (register 1) and protection (register 2) bits; see FLAG_DEFS.
enum FlagId : uint8_t {
  FLAG_RUNNING = 0,
  FLAG_CRANKING,
  FLAG_FULL_SYNC,
  FLAG_HALF_SYNC,
  FLAG_PROTECTION_ACTIVE,
  FLAG_SOFT_LIMITER,
  FLAG_SECOND_SPARK_TABLE,
  FLAG_HARDWARE_TEST_MODE,
  FLAG_RPM_LIMIT_PROTECTION,
  FLAG_BOOST_PROTECTION,
  FLAG_OIL_PROTECTION,
  FLAG_AFR_PROTECTION,
  FLAG_COOLANT_PROTECTION,
  FLAG_IO_ERROR,
  FLAG_COUNT,
};

// Reads a Speeduino ignition module's read-only Modbus slave (fork
// RAR/speeduino, branch modbus-rtu) as a second unit on the HSC941 hub's bus.
// It never writes to the module.
class SpeeduinoModbus : public Component, public smartgen_hsc941::BusCompanion {
 public:
  void set_hub(smartgen_hsc941::SmartgenHSC941 *hub) { this->hub_ = hub; }
  void set_address(uint8_t address) { this->address_ = address; }
  void set_retry_interval(uint32_t ms) { this->retry_interval_ms_ = ms; }
  void set_sensor(SensorId id, sensor::Sensor *s) { this->sensors_[id] = s; }
  void set_flag(FlagId id, binary_sensor::BinarySensor *b) { this->flags_[id] = b; }
  void set_connected_binary_sensor(binary_sensor::BinarySensor *b) { this->connected_bs_ = b; }
  void set_map_version_sensor(sensor::Sensor *s) { this->map_version_sensor_ = s; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // Runs on the hub's bus task.
  void poll_bus(smartgen_hsc941::SmartgenHSC941 *hub, smartgen_hsc941::LinkError hub_error,
                int engine_state) override;

  // `,"ignition":{...}` for the web dashboard. Readings are present only
  // while connected.
  void append_status_json(std::string &out) override;

  // --- Link state, separate from the HSC941's (main loop only) ---
  // The module is answering and its register map is one this code knows.
  bool is_connected() const { return this->state_ == STATE_ONLINE; }
  // The most recent read succeeded: the published values are current.
  bool has_fresh_data() const { return this->state_ == STATE_ONLINE && this->failures_ == 0; }
  // The module is silent and the controller reports the engine stopped. The
  // module has power only while the set is starting or running, so this is
  // its normal resting state and not a fault.
  bool is_powered_down() const { return this->powered_down_; }
  // The module answers but reports a register map version other than ours.
  bool is_map_unknown() const { return this->map_unknown_; }
  // "" while connected, otherwise why not.
  const char *get_status_text() const;
  // Last decoded value, or NAN when not connected or never read.
  float get_value(SensorId id) const { return this->values_[id]; }
  bool get_flag(FlagId id) const { return this->is_connected() && this->flag_values_[id]; }

  static constexpr uint16_t MAP_VERSION = 1;
  static constexpr uint16_t REGISTER_COUNT = 23;  // registers 0-22: all this module produces

 protected:
  enum State : uint8_t { STATE_UNKNOWN, STATE_ONLINE, STATE_OFFLINE };
  struct Result {
    bool ok;
    bool engine_stopped;  // the controller reported Standby in the same cycle
    smartgen_hsc941::LinkError error;
    uint16_t regs[REGISTER_COUNT];
  };

  void process_(const Result &result);
  void publish_readings_(const uint16_t *regs);
  void go_offline_();

  smartgen_hsc941::SmartgenHSC941 *hub_{nullptr};
  uint8_t address_{2};
  uint32_t retry_interval_ms_{30000};
  int last_engine_state_{-1};  // bus task only

  sensor::Sensor *sensors_[SENSOR_COUNT]{};
  binary_sensor::BinarySensor *flags_[FLAG_COUNT]{};
  binary_sensor::BinarySensor *connected_bs_{nullptr};
  sensor::Sensor *map_version_sensor_{nullptr};
  float values_[SENSOR_COUNT];
  bool flag_values_[FLAG_COUNT]{};

  // Main loop state
  State state_{STATE_UNKNOWN};
  uint8_t failures_{0};
  bool map_unknown_{false};
  bool powered_down_{false};
  uint16_t seen_map_version_{0};
  smartgen_hsc941::LinkError error_{smartgen_hsc941::LINK_OK};
  // Missed reads tolerated before the module is reported gone.
  static const uint8_t OFFLINE_AFTER = 3;

  // Bus task state
  uint8_t unanswered_{0};       // consecutive requests sent that got no usable reply
  uint32_t last_request_ms_{0};

  // Hand-off from the bus task to the main loop
  SemaphoreHandle_t mutex_{nullptr};
  volatile bool result_ready_{false};
  Result result_{};
};

}  // namespace speeduino_modbus
}  // namespace esphome
