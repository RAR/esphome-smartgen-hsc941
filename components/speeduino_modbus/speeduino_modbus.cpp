#include "speeduino_modbus.h"
#include "esphome/core/log.h"
#include <esp_timer.h>
#include <freertos/task.h>
#include <cmath>
#include <cstdio>

namespace esphome {
namespace speeduino_modbus {

using smartgen_hsc941::LinkError;

static const char *const TAG = "speeduino_modbus";

static const uint32_t INTER_FRAME_DELAY_MS = 5;

// Register map: modbusRegister_t in speeduino/comms_modbus.h is the authority.
// Zero-based addresses, big-endian 16-bit values. Registers 23-31 (TPS, O2,
// AFR target, VE, pulse width, fuel/oil pressure, speed, gear) are fuel
// injection values with no meaning on an ignition-only module and are not read.
static const uint8_t REG_MAP_VERSION = 0;
static const uint8_t REG_STATUS = 1;
static const uint8_t REG_PROTECTION = 2;

enum Kind : uint8_t { U16, S16, U32 };  // U32: high word first
struct SensorDef {
  uint8_t reg;
  Kind kind;
  float scale;
};
// Indexed by SensorId.
static const SensorDef SENSOR_DEFS[SENSOR_COUNT] = {
    {3, U16, 1.0f},     // RPM
    {4, U16, 1.0f},     // MAP, kPa
    {5, U16, 1.0f},     // barometer, kPa
    {6, S16, 1.0f},     // coolant, deg C
    {7, S16, 1.0f},     // intake air; on this module the board's own thermistor
    {8, U16, 0.1f},     // battery, 0.1 V
    {9, S16, 1.0f},     // ignition advance, degrees
    {10, U16, 0.001f},  // dwell, microseconds -> ms
    {11, U16, 1.0f},    // sync-loss counter
    {13, U16, 1.0f},    // main loops per second
    {14, U16, 1.0f},    // free RAM, bytes
    {16, U32, 1.0f},    // seconds since power on
    {18, U32, 1.0f},    // seconds the engine has been running (0 when stopped)
    {20, U16, 1.0f},    // frames heard on the bus
    {21, U16, 1.0f},    // replies sent
    {22, U16, 1.0f},    // exception replies sent
};

struct FlagDef {
  uint8_t reg;
  uint8_t bit;
};
// Indexed by FlagId.
static const FlagDef FLAG_DEFS[FLAG_COUNT] = {
    {REG_STATUS, 0},      // running
    {REG_STATUS, 1},      // cranking
    {REG_STATUS, 2},      // full sync
    {REG_STATUS, 3},      // half sync
    {REG_STATUS, 4},      // any engine protection active
    {REG_STATUS, 5},      // soft limiter
    {REG_STATUS, 6},      // second spark table in use
    {REG_STATUS, 7},      // hardware test mode
    {REG_PROTECTION, 0},  // RPM limit
    {REG_PROTECTION, 1},  // boost
    {REG_PROTECTION, 2},  // oil
    {REG_PROTECTION, 3},  // AFR
    {REG_PROTECTION, 4},  // coolant
    {REG_PROTECTION, 5},  // I/O pin error
};

// Names in the status JSON; indexed by SensorId and FlagId.
static const char *const SENSOR_KEYS[SENSOR_COUNT] = {
    "rpm",       "map",   "baro",     "coolant", "module_temp", "battery", "advance",     "dwell",
    "sync_loss", "loops", "free_ram", "uptime",  "run_time",    "frames",  "replies",     "exceptions",
};
static const char *const FLAG_KEYS[FLAG_COUNT] = {
    "running",      "cranking",  "full_sync", "half_sync", "protection", "soft_limiter", "second_table",
    "test_mode",    "prot_rpm",  "prot_boost", "prot_oil", "prot_afr",   "prot_coolant", "io_error",
};

static inline uint32_t now_ms() { return (uint32_t) (esp_timer_get_time() / 1000); }

// The gateway (or this device's network) is out of reach, so no unit behind it
// can be asked anything.
static bool gateway_down(LinkError error) {
  return error == smartgen_hsc941::LINK_NO_NETWORK || error == smartgen_hsc941::LINK_GATEWAY_UNREACHABLE ||
         error == smartgen_hsc941::LINK_GATEWAY_SILENT;
}

void SpeeduinoModbus::setup() {
  for (float &value : this->values_)
    value = NAN;
  this->mutex_ = xSemaphoreCreateMutex();
  if (this->mutex_ == nullptr) {
    ESP_LOGE(TAG, "Failed to create mutex");
    this->mark_failed();
  }
}

void SpeeduinoModbus::dump_config() {
  ESP_LOGCONFIG(TAG, "Speeduino Modbus (ignition module):");
  ESP_LOGCONFIG(TAG, "  Address: %u", this->address_);
  ESP_LOGCONFIG(TAG, "  Retry interval while silent: %u ms", (unsigned) this->retry_interval_ms_);
}

// ============================================================
//  Bus task: one read of registers 0-22
// ============================================================
void SpeeduinoModbus::poll_bus(smartgen_hsc941::SmartgenHSC941 *hub, LinkError hub_error, int engine_state) {
  if (this->mutex_ == nullptr)
    return;  // setup() has not run yet

  // The module has power only while the set is starting or running. When the
  // engine leaves Standby, ask on every cycle again at once: waiting out the
  // retry interval would miss the start.
  if (engine_state > 0 && this->last_engine_state_ == 0)
    this->unanswered_ = 0;
  if (engine_state >= 0)
    this->last_engine_state_ = engine_state;

  Result result{};
  result.engine_stopped = engine_state == 0;
  if (result.engine_stopped) {
    // Standby: the module has no power, so it is not asked at all. Each
    // unanswered request would hold the line for a full reply timeout.
    result.error = smartgen_hsc941::LINK_NO_RESPONSE;
    this->unanswered_ = 0;  // ask on the first cycle after Standby
  } else if (gateway_down(hub_error)) {
    // Nothing was sent, so nothing was wasted: ask again as soon as the
    // gateway is back instead of waiting out the retry interval.
    result.error = hub_error;
    this->unanswered_ = 0;
  } else {
    // A module that is switched off or not fitted costs a full reply timeout
    // on every request. Once it has missed enough to be reported gone, ask
    // only now and then, so the controller's poll cycle keeps its pace.
    const uint32_t now = now_ms();
    if (this->unanswered_ >= OFFLINE_AFTER && now - this->last_request_ms_ < this->retry_interval_ms_)
      return;
    this->last_request_ms_ = now;

    vTaskDelay(pdMS_TO_TICKS(INTER_FRAME_DELAY_MS));
    result.ok = hub->read_holding_registers_from(this->address_, 0, REGISTER_COUNT, result.regs);
    if (result.ok) {
      this->unanswered_ = 0;
    } else {
      result.error = hub->get_last_transaction_error();
      if (result.error == smartgen_hsc941::LINK_OK)
        result.error = smartgen_hsc941::LINK_BAD_RESPONSE;
      if (this->unanswered_ < OFFLINE_AFTER)
        this->unanswered_++;
    }
  }

  xSemaphoreTake(this->mutex_, portMAX_DELAY);
  this->result_ = result;
  this->result_ready_ = true;
  xSemaphoreGive(this->mutex_);
}

// ============================================================
//  Main loop: publish
// ============================================================
void SpeeduinoModbus::loop() {
  if (!this->result_ready_ || this->mutex_ == nullptr)
    return;

  Result result;
  xSemaphoreTake(this->mutex_, portMAX_DELAY);
  result = this->result_;
  this->result_ready_ = false;
  xSemaphoreGive(this->mutex_);

  this->process_(result);
}

void SpeeduinoModbus::process_(const Result &result) {
  if (result.ok && result.regs[REG_MAP_VERSION] != MAP_VERSION) {
    // The module is there, but its registers may mean something else now.
    // Showing wrong engine readings is worse than showing none.
    const uint16_t version = result.regs[REG_MAP_VERSION];
    if (!this->map_unknown_ || this->seen_map_version_ != version) {
      ESP_LOGE(TAG, "Unit %u reports register map version %u; this code knows version %u. Not decoding.",
               this->address_, version, MAP_VERSION);
    }
    this->map_unknown_ = true;
    this->seen_map_version_ = version;
    this->error_ = smartgen_hsc941::LINK_OK;
    this->failures_ = 0;
    if (this->map_version_sensor_ != nullptr)
      this->map_version_sensor_->publish_state(version);
    this->go_offline_();
    return;
  }

  if (result.ok) {
    this->map_unknown_ = false;
    this->powered_down_ = false;
    this->seen_map_version_ = MAP_VERSION;
    this->error_ = smartgen_hsc941::LINK_OK;
    this->failures_ = 0;
    if (this->state_ != STATE_ONLINE) {
      ESP_LOGI(TAG, "Unit %u is answering", this->address_);
      this->state_ = STATE_ONLINE;
      this->status_clear_warning();
      if (this->connected_bs_ != nullptr)
        this->connected_bs_->publish_state(true);
    }
    if (this->map_version_sensor_ != nullptr)
      this->map_version_sensor_->publish_state(MAP_VERSION);
    this->publish_readings_(result.regs);
    return;
  }

  this->map_unknown_ = false;
  this->error_ = result.error;

  // With the engine stopped the module is switched off and was not asked:
  // withdraw the readings, but raise no warning.
  const bool silent = result.error == smartgen_hsc941::LINK_NO_RESPONSE ||
                      result.error == smartgen_hsc941::LINK_CONTROLLER_SILENT;
  if (result.engine_stopped && silent) {
    if (!this->powered_down_)
      ESP_LOGI(TAG, "Engine stopped: unit %u is taken as switched off and not asked", this->address_);
    this->powered_down_ = true;
    this->failures_ = OFFLINE_AFTER;
    this->go_offline_();
    this->status_clear_warning();
    return;
  }
  if (this->powered_down_) {
    // The engine is starting: give the module the usual few polls to answer
    // before calling it missing.
    this->powered_down_ = false;
    this->state_ = STATE_UNKNOWN;
    this->failures_ = 0;
  }

  if (this->failures_ < OFFLINE_AFTER)
    this->failures_++;
  if (this->failures_ >= OFFLINE_AFTER && this->state_ != STATE_OFFLINE) {
    ESP_LOGW(TAG, "Unit %u is not answering (%s)", this->address_, this->get_status_text());
    this->go_offline_();
  }
}

void SpeeduinoModbus::publish_readings_(const uint16_t *regs) {
  for (uint8_t i = 0; i < SENSOR_COUNT; i++) {
    const SensorDef &def = SENSOR_DEFS[i];
    float value;
    switch (def.kind) {
      case S16:
        value = (float) (int16_t) regs[def.reg];
        break;
      case U32:
        value = (float) (((uint32_t) regs[def.reg] << 16) | regs[def.reg + 1]);
        break;
      default:
        value = (float) regs[def.reg];
        break;
    }
    value *= def.scale;
    this->values_[i] = value;
    if (this->sensors_[i] != nullptr)
      this->sensors_[i]->publish_state(value);
  }
  for (uint8_t i = 0; i < FLAG_COUNT; i++) {
    const bool on = (regs[FLAG_DEFS[i].reg] >> FLAG_DEFS[i].bit) & 0x01;
    this->flag_values_[i] = on;
    if (this->flags_[i] != nullptr)
      this->flags_[i]->publish_state(on);
  }
}

// Stale engine readings must not stay on show: sensors go to "unknown".
void SpeeduinoModbus::go_offline_() {
  if (this->state_ == STATE_OFFLINE)
    return;
  const bool had_data = this->state_ == STATE_ONLINE;
  this->state_ = STATE_OFFLINE;
  this->status_set_warning("Ignition module not readable");
  if (this->connected_bs_ != nullptr)
    this->connected_bs_->publish_state(false);
  for (uint8_t i = 0; i < SENSOR_COUNT; i++) {
    this->values_[i] = NAN;
    if (had_data && this->sensors_[i] != nullptr)
      this->sensors_[i]->publish_state(NAN);
  }
  for (uint8_t i = 0; i < FLAG_COUNT; i++) {
    this->flag_values_[i] = false;
    if (had_data && this->flags_[i] != nullptr)
      this->flags_[i]->invalidate_state();
  }
}

void SpeeduinoModbus::append_status_json(std::string &out) {
  char buf[40];
  snprintf(buf, sizeof(buf), ",\"ignition\":{\"address\":%u", this->address_);
  out += buf;
  out += ",\"connected\":";
  out += this->is_connected() ? "true" : "false";
  out += ",\"fresh\":";
  out += this->has_fresh_data() ? "true" : "false";
  out += ",\"status\":\"";
  out += this->get_status_text();
  out += '"';
  if (this->powered_down_)
    out += ",\"off\":true";
  if (this->map_unknown_) {
    snprintf(buf, sizeof(buf), ",\"map_version\":%u", this->seen_map_version_);
    out += buf;
  }
  if (this->is_connected()) {
    for (uint8_t i = 0; i < SENSOR_COUNT; i++) {
      const float value = this->values_[i];
      if (std::isnan(value))
        continue;
      // %.10g keeps a 32-bit seconds count exact and drops trailing zeros
      snprintf(buf, sizeof(buf), ",\"%s\":%.10g", SENSOR_KEYS[i], (double) value);
      out += buf;
    }
    out += ",\"flags\":{";
    for (uint8_t i = 0; i < FLAG_COUNT; i++) {
      if (i > 0)
        out += ',';
      out += '"';
      out += FLAG_KEYS[i];
      out += this->flag_values_[i] ? "\":true" : "\":false";
    }
    out += '}';
  }
  out += '}';
}

const char *SpeeduinoModbus::get_status_text() const {
  if (this->map_unknown_)
    return "Unknown register map";
  if (this->powered_down_)
    return "Off while the engine is stopped";
  if (this->state_ == STATE_UNKNOWN)
    return "Waiting for first reading";
  switch (this->error_) {
    case smartgen_hsc941::LINK_OK:
      return this->state_ == STATE_ONLINE ? "" : "Waiting for first reading";
    case smartgen_hsc941::LINK_NO_RESPONSE:
      return "No reply from ignition module";
    case smartgen_hsc941::LINK_CONTROLLER_SILENT:
      return "Gateway up, ignition module silent";
    case smartgen_hsc941::LINK_EXCEPTION:
      return "Ignition module rejected request";
    default:
      // Gateway and framing problems read the same for any unit.
      return smartgen_hsc941::SmartgenHSC941::link_error_text(this->error_);
  }
}

}  // namespace speeduino_modbus
}  // namespace esphome
