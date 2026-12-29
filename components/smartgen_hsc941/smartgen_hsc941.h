#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/button/button.h"
#include <driver/uart.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <functional>
#include <string>
#include <vector>

namespace esphome {
namespace smartgen_hsc941 {

// Forward declaration
class SmartgenHSC941;

// How Modbus frames reach the controller.
enum Transport : uint8_t {
  TRANSPORT_UART = 0,          // Modbus RTU on a local RS485 UART
  TRANSPORT_TCP = 1,           // Modbus TCP (MBAP header, no CRC) to a gateway/proxy
  TRANSPORT_RTU_OVER_TCP = 2,  // Raw Modbus RTU frames (with CRC) tunnelled over TCP
};

// Why the last poll failed. Lets the UIs tell "gateway unreachable" apart from
// "gateway fine, controller not answering it".
enum LinkError : uint8_t {
  LINK_OK = 0,
  LINK_NO_NETWORK,            // TCP: this device has no network yet
  LINK_GATEWAY_UNREACHABLE,   // TCP: resolve/connect/send failed or peer closed
  LINK_GATEWAY_SILENT,        // Modbus TCP: connected, but no reply at all
  LINK_NO_RESPONSE,           // UART / RTU-over-TCP: nothing came back
  LINK_CONTROLLER_SILENT,     // gateway exception 0x0A/0x0B: its serial side got no reply
  LINK_EXCEPTION,             // controller answered with a Modbus exception
  LINK_BAD_RESPONSE,          // CRC, address or length wrong
  LINK_BUSY,                  // bus mutex timeout
};

// Another Modbus device on the same bus (same RS485 line, or behind the same
// gateway), read through the hub's transport. The hub calls poll_bus() from
// the task that does its own Modbus I/O, after each of its own polls, so a
// companion never overlaps a controller request. hub_error is the outcome of
// the controller poll that just ran: when it says the gateway itself is out of
// reach there is no point sending anything. engine_state is the controller's
// engine running status from that poll (0 = Standby), or -1 when it was not
// read: a device powered only while the engine runs uses it to tell "switched
// off" from "broken".
class BusCompanion {
 public:
  virtual void poll_bus(SmartgenHSC941 *hub, LinkError hub_error, int engine_state) = 0;
  // Adds this device's part of the status JSON the web dashboard reads:
  // `,"<key>":{...}`, leading comma included. Called from the HTTP task.
  virtual void append_status_json(std::string &out) {}
};

// A load the panel can take off the generator before the transfer switch
// moves (the battery chargers, see components/genset_charger). The hub asks
// for the shed and holds the command back until it is done; see
// write_coil(). request_shed() and is_shed() are called from the poll task or
// the HTTP task and must not block; the rest are called from the HTTP task or
// the main loop.
// What a load controller shows of itself, for a local display.
struct LoadView {
  char key[16];   // status, as in the status JSON ("house", "charging", ...)
  char text[48];  // the same for people
  bool hold;
  float limit, min, max;  // A per charger; limit NaN until known
  float reduced_to;       // NaN unless cut back for a frequency sag
  float voltage;          // battery, NaN unknown
  uint8_t count;
  struct Item {
    char name[12];
    char note[32];  // "charging", "paused", "offline", an error...
    bool ok;        // false: the note is a problem
    bool charging;
    float power, current;  // NaN unknown or out of reach
  } items[4];
};

class LoadController {
 public:
  // Main loop only. False: nothing to show.
  virtual bool get_view(LoadView *out) { return false; }
  virtual void request_shed() = 0;
  virtual bool is_shed() = 0;
  // The user's controls, for the web and display components.
  virtual void set_hold(bool hold) = 0;
  virtual void set_limit(float amps) = 0;
};

class SmartgenButton : public button::Button, public Component {
 public:
  void set_parent(SmartgenHSC941 *parent) { this->parent_ = parent; }
  void set_coil_address(uint16_t address) { this->coil_address_ = address; }
  uint16_t get_coil_address() const { return this->coil_address_; }
  void press_action() override;

 protected:
  SmartgenHSC941 *parent_{nullptr};
  uint16_t coil_address_{0};
};

class SmartgenHSC941 : public PollingComponent {
 public:
  SmartgenHSC941() = default;

  // Configuration setters
  void set_address(uint8_t address) { this->address_ = address; }
  void set_baud_rate(uint32_t baud_rate) { this->baud_rate_ = baud_rate; }
  void set_tx_pin(int tx_pin) { this->tx_pin_ = tx_pin; }
  void set_rx_pin(int rx_pin) { this->rx_pin_ = rx_pin; }
  void set_flow_control_pin(int pin) { this->flow_control_pin_ = pin; }
  void set_rs485_hw_mode(bool enabled) { this->rs485_hw_mode_ = enabled; }
  void set_uart_num(int num) { this->uart_num_ = num; }
  void set_transport(Transport transport) { this->transport_ = transport; }
  void set_host(const std::string &host) { this->host_ = host; }
  void set_port(uint16_t port) { this->port_ = port; }

  // Component overrides
  void setup() override;
  void loop() override;
  void dump_config() override;
  // Closes the gateway connection before a restart (OTA, safe-mode reboot).
  // A gateway with a small client table and no idle timeout otherwise keeps
  // the dead connection's slot, and after a few restarts refuses this device.
  void on_shutdown() override;
  // How long to wait for a reply over TCP. Default 5 s; the host test shortens it.
  void set_tcp_response_timeout(uint32_t ms) { this->tcp_response_timeout_ms_ = ms; }
  void update() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // Remote control - write coil (function code 05H)
  // Blocking: acquires the bus mutex (up to 2 s) and runs a full transaction
  // (~500 ms). Safe to call from the HTTP task where the caller needs the
  // result. Do NOT call from the main loop — use queue_coil_write() instead.
  bool write_coil(uint16_t coil_address, bool value);

  // Non-blocking coil write for main-loop callers (buttons, display touch,
  // exercise scheduler). Enqueues the write and wakes the background poll task
  // to perform it; drops the write with a warning if the queue is full. Falls
  // back to a direct blocking write_coil() when no poll task exists.
  void queue_coil_write(uint16_t coil_address, bool value);

  // JSON status builder for web UI companion component
  void build_sensors_json(std::string &output);
  void build_binary_sensors_json(std::string &output);
  void build_status_json(std::string &output);

  // Read config parameter registers (0x0042-0x00E9, 168 regs) on demand
  // Returns true if all reads succeed.  data[] must hold at least 168 uint16_t.
  bool read_config_block(uint16_t *data);

  // --- Changing a setting ---
  // The settings table read at 0x004B-0x00E9 is written one register at a
  // time (FC06) at 1000 + (address - 0x4B). Only the addresses listed by
  // config_ranges() can be written, and only within their limits.
  struct ConfigRange {
    uint16_t address;  // read address, 0x4B-0xE9
    uint16_t min;      // raw register limits (manual Table 10)
    uint16_t max;
    const char *name;
    bool dangerous;  // written only when the caller passes allow_dangerous
  };
  static const ConfigRange *config_ranges(size_t *count);
  enum ConfigWriteResult : uint8_t {
    CFG_WRITE_OK = 0,
    CFG_WRITE_NOT_WRITABLE,  // address is not in config_ranges(), or is dangerous and that was not allowed
    CFG_WRITE_OUT_OF_RANGE,
    CFG_WRITE_NO_LINK,       // could not read the controller before writing; nothing was sent
    CFG_WRITE_NOT_STOPPED,   // engine state is not Standby; nothing was sent
    CFG_WRITE_NOT_APPLIED,   // read-back shows another value, or the controller rejected the write
    CFG_WRITE_UNVERIFIED,    // write sent, read-back failed: the setting may or may not have changed
    CFG_WRITE_CURVE_ORDER,   // a curve resistance would no longer lie between its neighbours; nothing was sent
  };
  struct ConfigWriteInfo {
    uint16_t old_value{0};  // before the write
    uint16_t read_back{0};  // after it (valid for OK and NOT_APPLIED)
    bool echoed{false};     // the controller acknowledged the write itself
  };
  static const char *config_write_result_text(ConfigWriteResult result);
  // Writes one setting and reads it back. `address` is the read address and
  // `value` the raw register value. Refuses unless the controller reports
  // Standby. Blocking (up to several seconds): never call it from the main
  // loop.
  ConfigWriteResult write_config_register(uint16_t address, uint16_t value, ConfigWriteInfo *info = nullptr,
                                          bool allow_dangerous = false);

  // --- Other units on the same bus (see BusCompanion) ---
  // Register before setup() runs (from generated code); the list is read by
  // the poll task afterwards and must not change.
  void register_bus_companion(BusCompanion *companion) { this->bus_companions_.push_back(companion); }
  // FC03 read from any unit address. Blocking; call it only from poll_bus().
  // On failure get_last_transaction_error() says why (LINK_OK if the reply
  // framed correctly but was not the expected read response).
  bool read_holding_registers_from(uint8_t unit, uint16_t start_address, uint16_t quantity, uint16_t *reg_data);
  LinkError get_last_transaction_error() const { return this->txn_error_; }

  // --- A load to shed before the transfer switch moves (see LoadController) ---
  // Set before setup() runs (from generated code).
  void set_load_controller(LoadController *c) { this->load_controller_ = c; }
  LoadController *get_load_controller() const { return this->load_controller_; }
  // Longest a command is held back waiting for the shed. It is always sent.
  static const uint32_t SHED_WAIT_MS = 3000;
  // Status coil 7 (generator on load) from the last good poll: where the
  // transfer switch is, when the controller operates it.
  bool is_gen_on_load() const { return this->get_coil(7); }
  // Engine running status (register 0x0022) from the last good poll, -1 before
  // the first. Check has_fresh_data() before acting on it.
  int get_engine_state() const { return this->engine_state_; }
  // Set by whoever runs the engine without meaning to load it (the web
  // component's exercise scheduler without load transfer).
  void set_exercise_unloaded(bool v) { this->exercise_unloaded_ = v; }
  bool is_exercise_unloaded() const { return this->exercise_unloaded_; }

  // Communication health
  bool is_connected() const { return this->comm_failures_ < MAX_FAILURES; }
  // True once at least one poll has succeeded and the link has not been lost
  // since — i.e. the published values are current enough to show.
  bool is_online() const { return this->has_data_ && this->is_connected(); }
  // True only while the most recent poll succeeded. Stricter than is_online(),
  // which tolerates a few misses: use it before acting on a reading.
  bool has_fresh_data() const { return this->has_data_ && this->comm_failures_ == 0; }
  // Reason the most recent poll failed (LINK_OK after a good one).
  LinkError get_link_error() const { return this->link_error_; }
  static const char *link_error_text(LinkError error);
  const char *get_link_error_text() const { return link_error_text(this->link_error_); }

  // Raw state of a status coil (protocol Table 3, addresses 0-87) from the
  // last successful poll, whether or not a binary sensor is configured for it.
  // Main loop only. False until the first coil read succeeds.
  bool get_coil(uint16_t address) const {
    if (!this->coils_valid_ || address >= sizeof(this->coil_snapshot_) * 8)
      return false;
    return (this->coil_snapshot_[address / 8] >> (address % 8)) & 0x01;
  }
  const uint8_t *get_coil_snapshot() const { return this->coil_snapshot_; }
  static constexpr size_t COIL_SNAPSHOT_SIZE = 11;

  // Called on the main loop with the outcome of every coil write (queued or
  // blocking), so UIs can report whether the controller accepted a command.
  void add_on_coil_write_callback(std::function<void(uint16_t, bool)> &&callback) {
    this->coil_write_callbacks_.push_back(std::move(callback));
  }

  // Engine running status register (0x0022) → display name, per protocol
  // Table 14 (docs/HSC941_Protocol_en.pdf). Returns "Unknown" for out-of-range.
  static const char *engine_state_text(int state);

  // Engine state accessors (for exercise scheduler / companion components)
  float get_engine_rpm() const {
    return (this->engine_speed_sensor_ && this->engine_speed_sensor_->has_state())
               ? this->engine_speed_sensor_->state : 0.0f;
  }
  bool is_engine_running() const { return this->get_engine_rpm() > 100.0f; }
  bool is_crank_failure() const {
    return (this->crank_failure_shutdown_bs_ && this->crank_failure_shutdown_bs_->state);
  }
  bool is_any_shutdown() const {
    return (this->common_shutdown_bs_ && this->common_shutdown_bs_->state);
  }
  bool is_start_relay_active() const {
    return (this->start_relay_output_bs_ && this->start_relay_output_bs_->state);
  }
  bool is_in_auto_mode() const {
    return (this->in_auto_mode_bs_ && this->in_auto_mode_bs_->state);
  }
  bool is_in_manual_mode() const {
    return (this->in_manual_mode_bs_ && this->in_manual_mode_bs_->state);
  }
  bool is_in_stop_mode() const {
    return (this->in_stop_mode_bs_ && this->in_stop_mode_bs_->state);
  }
  bool is_emergency_stop() const {
    return (this->emergency_stop_bs_ && this->emergency_stop_bs_->state) ||
           (this->emergency_stop_input_bs_ && this->emergency_stop_input_bs_->state);
  }

  // Sensor accessors (for companion components: web, display)
  sensor::Sensor *get_gen_voltage_a_sensor() const { return this->gen_voltage_a_sensor_; }
  sensor::Sensor *get_gen_voltage_b_sensor() const { return this->gen_voltage_b_sensor_; }
  sensor::Sensor *get_gen_voltage_c_sensor() const { return this->gen_voltage_c_sensor_; }
  sensor::Sensor *get_gen_frequency_sensor() const { return this->gen_frequency_sensor_; }
  sensor::Sensor *get_engine_speed_sensor() const { return this->engine_speed_sensor_; }
  sensor::Sensor *get_water_temp_sensor() const { return this->water_temp_sensor_; }
  sensor::Sensor *get_oil_pressure_sensor() const { return this->oil_pressure_sensor_; }
  sensor::Sensor *get_aux_sensor_1() const { return this->aux_sensor_1_sensor_; }
  sensor::Sensor *get_total_hours_sensor() const { return this->engine_total_hours_sensor_; }
  sensor::Sensor *get_total_start_times_sensor() const { return this->total_start_times_sensor_; }
  sensor::Sensor *get_battery_voltage_sensor() const { return this->battery_voltage_sensor_; }
  sensor::Sensor *get_charge_voltage_sensor() const { return this->charge_voltage_sensor_; }
  sensor::Sensor *get_phase_a_current_sensor() const { return this->phase_a_current_sensor_; }
  sensor::Sensor *get_phase_b_current_sensor() const { return this->phase_b_current_sensor_; }
  sensor::Sensor *get_phase_c_current_sensor() const { return this->phase_c_current_sensor_; }
  sensor::Sensor *get_phase_c_active_power_sensor() const { return this->phase_c_active_power_sensor_; }
  sensor::Sensor *get_phase_a_active_power_sensor() const { return this->phase_a_active_power_sensor_; }
  sensor::Sensor *get_phase_b_active_power_sensor() const { return this->phase_b_active_power_sensor_; }
  sensor::Sensor *get_gen_voltage_ab_sensor() const { return this->gen_voltage_ab_sensor_; }
  sensor::Sensor *get_gen_voltage_bc_sensor() const { return this->gen_voltage_bc_sensor_; }
  sensor::Sensor *get_gen_voltage_ca_sensor() const { return this->gen_voltage_ca_sensor_; }
  sensor::Sensor *get_total_active_power_sensor() const { return this->total_active_power_sensor_; }
  sensor::Sensor *get_reactive_power_sensor() const { return this->reactive_power_sensor_; }
  sensor::Sensor *get_apparent_power_sensor() const { return this->apparent_power_sensor_; }
  sensor::Sensor *get_power_factor_sensor() const { return this->power_factor_sensor_; }
  sensor::Sensor *get_output_load_percent_sensor() const { return this->output_load_percent_sensor_; }
  sensor::Sensor *get_engine_running_status_sensor() const { return this->engine_running_status_sensor_; }

  // ===== SENSOR SETTERS (Function Code 03H - Holding Registers) =====
  void set_gen_voltage_a_sensor(sensor::Sensor *s) { this->gen_voltage_a_sensor_ = s; }
  void set_gen_voltage_b_sensor(sensor::Sensor *s) { this->gen_voltage_b_sensor_ = s; }
  void set_gen_voltage_c_sensor(sensor::Sensor *s) { this->gen_voltage_c_sensor_ = s; }
  void set_gen_voltage_ab_sensor(sensor::Sensor *s) { this->gen_voltage_ab_sensor_ = s; }
  void set_gen_voltage_bc_sensor(sensor::Sensor *s) { this->gen_voltage_bc_sensor_ = s; }
  void set_gen_voltage_ca_sensor(sensor::Sensor *s) { this->gen_voltage_ca_sensor_ = s; }
  void set_gen_frequency_sensor(sensor::Sensor *s) { this->gen_frequency_sensor_ = s; }
  void set_phase_a_current_sensor(sensor::Sensor *s) { this->phase_a_current_sensor_ = s; }
  void set_phase_b_current_sensor(sensor::Sensor *s) { this->phase_b_current_sensor_ = s; }
  void set_phase_c_current_sensor(sensor::Sensor *s) { this->phase_c_current_sensor_ = s; }
  void set_water_temp_sensor(sensor::Sensor *s) { this->water_temp_sensor_ = s; }
  void set_water_temp_resistance_sensor(sensor::Sensor *s) { this->water_temp_resistance_sensor_ = s; }
  void set_oil_pressure_sensor(sensor::Sensor *s) { this->oil_pressure_sensor_ = s; }
  void set_oil_pressure_resistance_sensor(sensor::Sensor *s) { this->oil_pressure_resistance_sensor_ = s; }
  void set_aux_sensor_1_sensor(sensor::Sensor *s) { this->aux_sensor_1_sensor_ = s; }
  void set_aux_sensor_1_resistance_sensor(sensor::Sensor *s) { this->aux_sensor_1_resistance_sensor_ = s; }
  void set_engine_speed_sensor(sensor::Sensor *s) { this->engine_speed_sensor_ = s; }
  void set_battery_voltage_sensor(sensor::Sensor *s) { this->battery_voltage_sensor_ = s; }
  void set_charge_voltage_sensor(sensor::Sensor *s) { this->charge_voltage_sensor_ = s; }
  void set_controller_year_sensor(sensor::Sensor *s) { this->controller_year_sensor_ = s; }
  void set_controller_month_sensor(sensor::Sensor *s) { this->controller_month_sensor_ = s; }
  void set_controller_day_sensor(sensor::Sensor *s) { this->controller_day_sensor_ = s; }
  void set_controller_weekday_sensor(sensor::Sensor *s) { this->controller_weekday_sensor_ = s; }
  void set_controller_hour_sensor(sensor::Sensor *s) { this->controller_hour_sensor_ = s; }
  void set_controller_minute_sensor(sensor::Sensor *s) { this->controller_minute_sensor_ = s; }
  void set_controller_second_sensor(sensor::Sensor *s) { this->controller_second_sensor_ = s; }
  void set_engine_running_status_sensor(sensor::Sensor *s) { this->engine_running_status_sensor_ = s; }
  void set_engine_delay_sensor(sensor::Sensor *s) { this->engine_delay_sensor_ = s; }
  void set_auto_running_status_sensor(sensor::Sensor *s) { this->auto_running_status_sensor_ = s; }
  void set_auto_delay_sensor(sensor::Sensor *s) { this->auto_delay_sensor_ = s; }
  void set_engine_total_hours_sensor(sensor::Sensor *s) { this->engine_total_hours_sensor_ = s; }
  void set_engine_total_minutes_sensor(sensor::Sensor *s) { this->engine_total_minutes_sensor_ = s; }
  void set_engine_total_seconds_sensor(sensor::Sensor *s) { this->engine_total_seconds_sensor_ = s; }
  void set_total_start_times_sensor(sensor::Sensor *s) { this->total_start_times_sensor_ = s; }
  void set_total_energy_sensor(sensor::Sensor *s) { this->total_energy_sensor_ = s; }
  void set_software_version_sensor(sensor::Sensor *s) { this->software_version_sensor_ = s; }
  void set_hardware_version_sensor(sensor::Sensor *s) { this->hardware_version_sensor_ = s; }
  void set_phase_a_angle_sensor(sensor::Sensor *s) { this->phase_a_angle_sensor_ = s; }
  void set_phase_b_angle_sensor(sensor::Sensor *s) { this->phase_b_angle_sensor_ = s; }
  void set_phase_c_angle_sensor(sensor::Sensor *s) { this->phase_c_angle_sensor_ = s; }
  void set_phase_a_active_power_sensor(sensor::Sensor *s) { this->phase_a_active_power_sensor_ = s; }
  void set_phase_b_active_power_sensor(sensor::Sensor *s) { this->phase_b_active_power_sensor_ = s; }
  void set_phase_c_active_power_sensor(sensor::Sensor *s) { this->phase_c_active_power_sensor_ = s; }
  void set_total_active_power_sensor(sensor::Sensor *s) { this->total_active_power_sensor_ = s; }
  void set_reactive_power_sensor(sensor::Sensor *s) { this->reactive_power_sensor_ = s; }
  void set_apparent_power_sensor(sensor::Sensor *s) { this->apparent_power_sensor_ = s; }
  void set_power_factor_sensor(sensor::Sensor *s) { this->power_factor_sensor_ = s; }
  void set_output_load_percent_sensor(sensor::Sensor *s) { this->output_load_percent_sensor_ = s; }
  void set_release_year_sensor(sensor::Sensor *s) { this->release_year_sensor_ = s; }
  void set_release_month_sensor(sensor::Sensor *s) { this->release_month_sensor_ = s; }
  void set_release_day_sensor(sensor::Sensor *s) { this->release_day_sensor_ = s; }

  // ===== BINARY SENSOR SETTERS (Function Code 01H - Coils) =====
  void set_common_alarm_binary_sensor(binary_sensor::BinarySensor *s) { this->common_alarm_bs_ = s; }
  void set_common_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->common_warning_bs_ = s; }
  void set_common_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->common_shutdown_bs_ = s; }
  void set_gen_on_load_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_on_load_bs_ = s; }
  void set_emergency_stop_binary_sensor(binary_sensor::BinarySensor *s) { this->emergency_stop_bs_ = s; }
  void set_overspeed_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->overspeed_shutdown_bs_ = s; }
  void set_underspeed_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->underspeed_shutdown_bs_ = s; }
  void set_loss_speed_signal_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->loss_speed_signal_shutdown_bs_ = s; }
  void set_gen_overfrequency_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_overfrequency_shutdown_bs_ = s; }
  void set_gen_underfrequency_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_underfrequency_shutdown_bs_ = s; }
  void set_gen_overvoltage_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_overvoltage_shutdown_bs_ = s; }
  void set_gen_undervoltage_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_undervoltage_shutdown_bs_ = s; }
  void set_gen_overcurrent_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->gen_overcurrent_shutdown_bs_ = s; }
  void set_crank_failure_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->crank_failure_shutdown_bs_ = s; }
  void set_high_temp_shutdown_in_binary_sensor(binary_sensor::BinarySensor *s) { this->high_temp_shutdown_in_bs_ = s; }
  void set_low_op_shutdown_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_op_shutdown_in_bs_ = s; }
  void set_no_gen_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->no_gen_shutdown_bs_ = s; }
  void set_external_shutdown_input_binary_sensor(binary_sensor::BinarySensor *s) { this->external_shutdown_input_bs_ = s; }
  void set_low_fuel_level_shutdown_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_fuel_level_shutdown_in_bs_ = s; }
  void set_low_coolant_level_shutdown_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_coolant_level_shutdown_in_bs_ = s; }
  void set_high_temp_warning_in_binary_sensor(binary_sensor::BinarySensor *s) { this->high_temp_warning_in_bs_ = s; }
  void set_low_op_warning_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_op_warning_in_bs_ = s; }
  void set_stop_failure_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->stop_failure_warning_bs_ = s; }
  void set_low_fuel_level_warning_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_fuel_level_warning_in_bs_ = s; }
  void set_charging_failure_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->charging_failure_warning_bs_ = s; }
  void set_battery_undervoltage_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->battery_undervoltage_warning_bs_ = s; }
  void set_battery_overvoltage_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->battery_overvoltage_warning_bs_ = s; }
  void set_external_warning_input_binary_sensor(binary_sensor::BinarySensor *s) { this->external_warning_input_bs_ = s; }
  void set_loss_speed_signal_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->loss_speed_signal_warning_bs_ = s; }
  void set_low_coolant_level_warning_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_coolant_level_warning_in_bs_ = s; }
  void set_temp_sensor_open_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->temp_sensor_open_warning_bs_ = s; }
  void set_op_sensor_open_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->op_sensor_open_warning_bs_ = s; }
  void set_aux_sensor_open_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_sensor_open_warning_bs_ = s; }
  void set_aux_sensor_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_sensor_warning_bs_ = s; }
  void set_aux_sensor_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_sensor_shutdown_bs_ = s; }
  void set_in_auto_mode_binary_sensor(binary_sensor::BinarySensor *s) { this->in_auto_mode_bs_ = s; }
  void set_in_manual_mode_binary_sensor(binary_sensor::BinarySensor *s) { this->in_manual_mode_bs_ = s; }
  void set_in_stop_mode_binary_sensor(binary_sensor::BinarySensor *s) { this->in_stop_mode_bs_ = s; }
  void set_temp_sensor_open_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->temp_sensor_open_shutdown_bs_ = s; }
  void set_op_sensor_open_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->op_sensor_open_shutdown_bs_ = s; }
  void set_low_engine_oil_level_shutdown_in_binary_sensor(binary_sensor::BinarySensor *s) { this->low_engine_oil_level_shutdown_in_bs_ = s; }
  void set_aux_sensor_open_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_sensor_open_shutdown_bs_ = s; }
  void set_emergency_stop_input_binary_sensor(binary_sensor::BinarySensor *s) { this->emergency_stop_input_bs_ = s; }
  void set_aux_input_1_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_1_bs_ = s; }
  void set_aux_input_2_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_2_bs_ = s; }
  void set_aux_input_3_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_3_bs_ = s; }
  void set_aux_input_4_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_4_bs_ = s; }
  void set_aux_input_5_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_5_bs_ = s; }
  void set_aux_input_6_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_input_6_bs_ = s; }
  void set_start_relay_output_binary_sensor(binary_sensor::BinarySensor *s) { this->start_relay_output_bs_ = s; }
  void set_fuel_relay_output_binary_sensor(binary_sensor::BinarySensor *s) { this->fuel_relay_output_bs_ = s; }
  void set_aux_output_1_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_output_1_bs_ = s; }
  void set_aux_output_2_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_output_2_bs_ = s; }
  void set_aux_output_3_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_output_3_bs_ = s; }
  void set_aux_output_4_binary_sensor(binary_sensor::BinarySensor *s) { this->aux_output_4_bs_ = s; }
  void set_high_temp_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->high_temp_shutdown_bs_ = s; }
  void set_low_op_shutdown_binary_sensor(binary_sensor::BinarySensor *s) { this->low_op_shutdown_bs_ = s; }
  void set_high_temp_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->high_temp_warning_bs_ = s; }
  void set_low_op_warning_binary_sensor(binary_sensor::BinarySensor *s) { this->low_op_warning_bs_ = s; }

  // ===== BUTTON SETTERS =====
  void set_engine_start_button(SmartgenButton *b) { this->engine_start_button_ = b; }
  void set_engine_stop_button(SmartgenButton *b) { this->engine_stop_button_ = b; }
  void set_engine_auto_button(SmartgenButton *b) { this->engine_auto_button_ = b; }
  void set_engine_manual_button(SmartgenButton *b) { this->engine_manual_button_ = b; }
  void set_gen_switch_off_button(SmartgenButton *b) { this->gen_switch_off_button_ = b; }
  void set_gen_switch_on_button(SmartgenButton *b) { this->gen_switch_on_button_ = b; }
  void set_fault_reset_button(SmartgenButton *b) { this->fault_reset_button_ = b; }

 protected:
  // UART / RS485 configuration
  uint8_t address_{1};
  uint32_t baud_rate_{9600};
  int tx_pin_{-1};
  int rx_pin_{-1};
  int flow_control_pin_{-1};
  bool rs485_hw_mode_{false};
  int uart_num_{1};
  uart_port_t uart_port_{UART_NUM_1};
  SemaphoreHandle_t bus_mutex_{nullptr};

  // TCP configuration / state (transport_ != TRANSPORT_UART)
  Transport transport_{TRANSPORT_UART};
  std::string host_;
  uint16_t port_{502};
  volatile bool shutting_down_{false};  // no new connections once set
  uint32_t tcp_response_timeout_ms_{5000};
  uint8_t mbap_timeouts_{0};            // consecutive, guarded by bus_mutex_
  // Long enough to outlast one transaction that runs into its reply timeout.
  uint32_t bus_mutex_timeout_ms_() const { return this->is_tcp_() ? this->tcp_response_timeout_ms_ + 1000 : 2000; }
  int sock_{-1};                // guarded by bus_mutex_
  uint16_t transaction_id_{0};  // Modbus TCP transaction counter
  bool is_tcp_() const { return this->transport_ != TRANSPORT_UART; }
  bool tcp_connect_();
  void tcp_close_();
  bool tcp_send_(const uint8_t *data, size_t len);
  // Reads up to max_len bytes, waiting at most timeout_ms for the first one.
  // Returns the byte count, 0 on timeout, -1 if the connection was lost.
  int tcp_recv_(uint8_t *data, size_t max_len, uint32_t timeout_ms);
  // Reads exactly len bytes before start_ms + timeout_ms; false on timeout or loss.
  bool tcp_recv_exact_(uint8_t *data, size_t len, uint32_t start_ms, uint32_t timeout_ms);
  void tcp_drain_();

  // Communication helpers.
  // A request/response here is the Modbus frame WITHOUT transport framing:
  // [unit address][function][data...] — no CRC and no MBAP header. The transport
  // adds and checks those. expected_len is the length of a normal response in
  // the same form; response[] must hold at least expected_len bytes.
  bool init_uart_();
  bool send_and_receive_(const uint8_t *request, size_t req_len, uint8_t *response, size_t *resp_len, size_t expected_len,
                        uint32_t timeout_ms = 0);
  bool transact_rtu_(const uint8_t *request, size_t req_len, uint8_t *response, size_t *resp_len, size_t expected_len,
                    uint32_t timeout_ms = 0);
  bool transact_mbap_(const uint8_t *request, size_t req_len, uint8_t *response, size_t *resp_len, size_t expected_len,
                     uint32_t timeout_ms = 0);
  bool read_coils_(uint16_t start_address, uint16_t quantity, uint8_t *coil_data, size_t *data_len);
  bool read_holding_registers_(uint16_t start_address, uint16_t quantity, uint16_t *reg_data) {
    return this->read_holding_registers_from(this->address_, start_address, quantity, reg_data);
  }
  void set_flow_control_(bool transmit);

  // CRC-16 Modbus
  static uint16_t crc16_(const uint8_t *data, size_t length);

  // Data processing
  void process_coil_data_(const uint8_t *data, size_t data_len, uint16_t start_address, uint16_t quantity);
  void process_register_data_(const uint16_t *data, uint16_t start_address, uint16_t quantity);

  // Helper to publish binary sensor from coil bit
  void publish_coil_bit_(binary_sensor::BinarySensor *bs, const uint8_t *data, uint16_t bit_offset);

  // Communication state
  bool has_data_{false};
  bool coils_valid_{false};
  uint8_t coil_snapshot_[COIL_SNAPSHOT_SIZE]{};
  uint8_t comm_failures_{0};
  LinkError link_error_{LINK_OK};           // main loop: reason for the last failed poll
  volatile LinkError txn_error_{LINK_OK};   // bus task: reason the last transaction failed
  bool fail_(LinkError error) {
    this->txn_error_ = error;
    return false;
  }
  static LinkError exception_error_(uint8_t code) {
    return (code == 0x0A || code == 0x0B) ? LINK_CONTROLLER_SILENT : LINK_EXCEPTION;
  }
  static const uint8_t MAX_FAILURES = 5;

  // Background polling task. The task fills a PollResult and hands it to the
  // main loop under poll_mutex_, so a poll that starts while the loop is still
  // publishing the previous one can't overwrite the data being read.
  struct PollResult {
    uint8_t coil_data[16];
    size_t coil_data_len;
    uint16_t reg_data[64];
    bool coils_ok;
    bool regs_ok;
    LinkError error;
  };
  TaskHandle_t poll_task_{nullptr};
  TaskHandle_t main_task_{nullptr};  // the task setup() ran on: the main loop

  LoadController *load_controller_{nullptr};
  volatile int engine_state_{-1};
  volatile bool exercise_unloaded_{false};
  void wait_for_load_shed_(uint16_t coil_address);
  // A wait that ran out: commands that follow within SHED_BURST_MS are part of
  // the same action (stop, then auto) and are not held again.
  static const uint32_t SHED_BURST_MS = 10000;
  volatile bool shed_timed_out_{false};
  volatile uint32_t shed_timed_out_ms_{0};
  SemaphoreHandle_t poll_mutex_{nullptr};
  volatile bool poll_data_ready_{false};
  PollResult poll_result_{};
  static void poll_task_func_(void *arg);
  void do_poll_();
  void process_poll_results_(const PollResult &result);
  std::vector<BusCompanion *> bus_companions_;

  // Async coil-write queue drained by the poll task (see queue_coil_write)
  QueueHandle_t coil_write_queue_{nullptr};
  void drain_coil_write_queue_();

  // Coil-write outcomes, posted from whichever task did the write and
  // delivered to the callbacks from loop()
  QueueHandle_t coil_result_queue_{nullptr};
  std::vector<std::function<void(uint16_t, bool)>> coil_write_callbacks_;
  void dispatch_coil_write_results_();

  // ===== SENSOR POINTERS =====
  sensor::Sensor *gen_voltage_a_sensor_{nullptr};
  sensor::Sensor *gen_voltage_b_sensor_{nullptr};
  sensor::Sensor *gen_voltage_c_sensor_{nullptr};
  sensor::Sensor *gen_voltage_ab_sensor_{nullptr};
  sensor::Sensor *gen_voltage_bc_sensor_{nullptr};
  sensor::Sensor *gen_voltage_ca_sensor_{nullptr};
  sensor::Sensor *gen_frequency_sensor_{nullptr};
  sensor::Sensor *phase_a_current_sensor_{nullptr};
  sensor::Sensor *phase_b_current_sensor_{nullptr};
  sensor::Sensor *phase_c_current_sensor_{nullptr};
  sensor::Sensor *water_temp_sensor_{nullptr};
  sensor::Sensor *water_temp_resistance_sensor_{nullptr};
  sensor::Sensor *oil_pressure_sensor_{nullptr};
  sensor::Sensor *oil_pressure_resistance_sensor_{nullptr};
  sensor::Sensor *aux_sensor_1_sensor_{nullptr};
  sensor::Sensor *aux_sensor_1_resistance_sensor_{nullptr};
  sensor::Sensor *engine_speed_sensor_{nullptr};
  sensor::Sensor *battery_voltage_sensor_{nullptr};
  sensor::Sensor *charge_voltage_sensor_{nullptr};
  sensor::Sensor *controller_year_sensor_{nullptr};
  sensor::Sensor *controller_month_sensor_{nullptr};
  sensor::Sensor *controller_day_sensor_{nullptr};
  sensor::Sensor *controller_weekday_sensor_{nullptr};
  sensor::Sensor *controller_hour_sensor_{nullptr};
  sensor::Sensor *controller_minute_sensor_{nullptr};
  sensor::Sensor *controller_second_sensor_{nullptr};
  sensor::Sensor *engine_running_status_sensor_{nullptr};
  sensor::Sensor *engine_delay_sensor_{nullptr};
  sensor::Sensor *auto_running_status_sensor_{nullptr};
  sensor::Sensor *auto_delay_sensor_{nullptr};
  sensor::Sensor *engine_total_hours_sensor_{nullptr};
  sensor::Sensor *engine_total_minutes_sensor_{nullptr};
  sensor::Sensor *engine_total_seconds_sensor_{nullptr};
  sensor::Sensor *total_start_times_sensor_{nullptr};
  sensor::Sensor *total_energy_sensor_{nullptr};
  sensor::Sensor *software_version_sensor_{nullptr};
  sensor::Sensor *hardware_version_sensor_{nullptr};
  sensor::Sensor *phase_a_angle_sensor_{nullptr};
  sensor::Sensor *phase_b_angle_sensor_{nullptr};
  sensor::Sensor *phase_c_angle_sensor_{nullptr};
  sensor::Sensor *phase_a_active_power_sensor_{nullptr};
  sensor::Sensor *phase_b_active_power_sensor_{nullptr};
  sensor::Sensor *phase_c_active_power_sensor_{nullptr};
  sensor::Sensor *total_active_power_sensor_{nullptr};
  sensor::Sensor *reactive_power_sensor_{nullptr};
  sensor::Sensor *apparent_power_sensor_{nullptr};
  sensor::Sensor *power_factor_sensor_{nullptr};
  sensor::Sensor *output_load_percent_sensor_{nullptr};
  sensor::Sensor *release_year_sensor_{nullptr};
  sensor::Sensor *release_month_sensor_{nullptr};
  sensor::Sensor *release_day_sensor_{nullptr};

  // ===== BINARY SENSOR POINTERS =====
  binary_sensor::BinarySensor *common_alarm_bs_{nullptr};
  binary_sensor::BinarySensor *common_warning_bs_{nullptr};
  binary_sensor::BinarySensor *common_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_on_load_bs_{nullptr};
  binary_sensor::BinarySensor *emergency_stop_bs_{nullptr};
  binary_sensor::BinarySensor *overspeed_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *underspeed_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *loss_speed_signal_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_overfrequency_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_underfrequency_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_overvoltage_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_undervoltage_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *gen_overcurrent_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *crank_failure_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *high_temp_shutdown_in_bs_{nullptr};
  binary_sensor::BinarySensor *low_op_shutdown_in_bs_{nullptr};
  binary_sensor::BinarySensor *no_gen_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *external_shutdown_input_bs_{nullptr};
  binary_sensor::BinarySensor *low_fuel_level_shutdown_in_bs_{nullptr};
  binary_sensor::BinarySensor *low_coolant_level_shutdown_in_bs_{nullptr};
  binary_sensor::BinarySensor *high_temp_warning_in_bs_{nullptr};
  binary_sensor::BinarySensor *low_op_warning_in_bs_{nullptr};
  binary_sensor::BinarySensor *stop_failure_warning_bs_{nullptr};
  binary_sensor::BinarySensor *low_fuel_level_warning_in_bs_{nullptr};
  binary_sensor::BinarySensor *charging_failure_warning_bs_{nullptr};
  binary_sensor::BinarySensor *battery_undervoltage_warning_bs_{nullptr};
  binary_sensor::BinarySensor *battery_overvoltage_warning_bs_{nullptr};
  binary_sensor::BinarySensor *external_warning_input_bs_{nullptr};
  binary_sensor::BinarySensor *loss_speed_signal_warning_bs_{nullptr};
  binary_sensor::BinarySensor *low_coolant_level_warning_in_bs_{nullptr};
  binary_sensor::BinarySensor *temp_sensor_open_warning_bs_{nullptr};
  binary_sensor::BinarySensor *op_sensor_open_warning_bs_{nullptr};
  binary_sensor::BinarySensor *aux_sensor_open_warning_bs_{nullptr};
  binary_sensor::BinarySensor *aux_sensor_warning_bs_{nullptr};
  binary_sensor::BinarySensor *aux_sensor_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *in_auto_mode_bs_{nullptr};
  binary_sensor::BinarySensor *in_manual_mode_bs_{nullptr};
  binary_sensor::BinarySensor *in_stop_mode_bs_{nullptr};
  binary_sensor::BinarySensor *temp_sensor_open_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *op_sensor_open_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *low_engine_oil_level_shutdown_in_bs_{nullptr};
  binary_sensor::BinarySensor *aux_sensor_open_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *emergency_stop_input_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_1_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_2_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_3_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_4_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_5_bs_{nullptr};
  binary_sensor::BinarySensor *aux_input_6_bs_{nullptr};
  binary_sensor::BinarySensor *start_relay_output_bs_{nullptr};
  binary_sensor::BinarySensor *fuel_relay_output_bs_{nullptr};
  binary_sensor::BinarySensor *aux_output_1_bs_{nullptr};
  binary_sensor::BinarySensor *aux_output_2_bs_{nullptr};
  binary_sensor::BinarySensor *aux_output_3_bs_{nullptr};
  binary_sensor::BinarySensor *aux_output_4_bs_{nullptr};
  binary_sensor::BinarySensor *high_temp_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *low_op_shutdown_bs_{nullptr};
  binary_sensor::BinarySensor *high_temp_warning_bs_{nullptr};
  binary_sensor::BinarySensor *low_op_warning_bs_{nullptr};

  // ===== BUTTON POINTERS =====
  SmartgenButton *engine_start_button_{nullptr};
  SmartgenButton *engine_stop_button_{nullptr};
  SmartgenButton *engine_auto_button_{nullptr};
  SmartgenButton *engine_manual_button_{nullptr};
  SmartgenButton *gen_switch_off_button_{nullptr};
  SmartgenButton *gen_switch_on_button_{nullptr};
  SmartgenButton *fault_reset_button_{nullptr};
};

}  // namespace smartgen_hsc941
}  // namespace esphome
