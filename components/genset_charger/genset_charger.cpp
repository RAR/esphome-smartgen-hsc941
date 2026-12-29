#include "genset_charger.h"

#include <cmath>
#include <cstring>

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome {
namespace genset_charger {

static const char *const TAG = "genset_charger";
static const uint32_t TICK_MS = 250;

void GensetCharger::add_charger(const char *name, switch_::Switch *pause, number::Number *limit,
                                binary_sensor::BinarySensor *online) {
  if (this->cfg_.count >= MAX_CHARGERS)
    return;
  Charger &c = this->chargers_[this->cfg_.count++];
  c.name = name;
  c.pause = pause;
  c.limit = limit;
  c.online = online;
}

void GensetCharger::set_limit(float amps) {
  if (!std::isnan(amps))
    this->limit_request_.store(amps);
}

void GensetCharger::setup() {
  this->json_mutex_ = xSemaphoreCreateMutex();
  this->core_.configure(this->cfg_);

  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    Charger *c = &this->chargers_[i];
    // A switch's state is only meaningful once the charger has reported it.
    c->pause->add_on_state_callback([c](bool) { c->paused_known = true; });
  }

  this->pref_ = global_preferences->make_preference<Saved>(fnv1_hash("genset_charger.v1"));
  Saved s{};
  if (this->pref_.load(&s) && s.magic == SAVED_MAGIC) {
    this->core_.restore(s.hold != 0, s.set_max, {s.active, s.was_charging_mask});
    this->saved_ = s;
    ESP_LOGI(TAG, "Restored: hold %s, limit %.0f A%s", s.hold ? "on" : "off", s.set_max,
             s.active ? ", a generator run was in progress" : "");
  } else {
    this->saved_ = {SAVED_MAGIC, 0, 0, 0, NAN};
  }
}

void GensetCharger::dump_config() {
  ESP_LOGCONFIG(TAG, "Genset chargers: %u", this->cfg_.count);
  for (uint8_t i = 0; i < this->cfg_.count; i++)
    ESP_LOGCONFIG(TAG, "  %u: %s", i + 1, this->chargers_[i].name);
  ESP_LOGCONFIG(TAG, "  Current %.0f to %.0f A per charger, stagger %u s", this->cfg_.min_current,
                this->cfg_.max_current, (unsigned) (this->cfg_.stagger_ms / 1000));
  ESP_LOGCONFIG(TAG, "  Frequency: cut below %.1f Hz, restore above %.1f Hz", this->cfg_.sag_hz, this->cfg_.recover_hz);
  if (this->hub_ == nullptr || this->hub_->get_gen_frequency_sensor() == nullptr)
    ESP_LOGW(TAG, "  No gen_frequency sensor on the hub: the current is not cut when the frequency sags");
}

void GensetCharger::loop() {
  const uint32_t now = millis();
  if ((now - this->last_tick_) < TICK_MS)
    return;
  this->last_tick_ = now;

  // The user's controls, from the web page or the touch panel.
  const int hold = this->hold_request_.exchange(-1);
  if (hold >= 0) {
    ESP_LOGI(TAG, "Hold %s", hold ? "set" : "released");
    this->core_.user_hold(hold != 0);
  }
  const float limit = this->limit_request_.exchange(NAN);
  if (!std::isnan(limit)) {
    ESP_LOGI(TAG, "Limit set to %.0f A per charger", limit);
    this->core_.user_limit(limit);
  }
  if (this->shed_request_.exchange(false)) {
    ESP_LOGI(TAG, "A command is about to move the load: pausing the chargers");
    this->core_.request_shed();
  }

  CoreIn in{};
  in.now_ms = now;
  in.hub_fresh = this->hub_->has_fresh_data();
  in.engine_state = this->hub_->get_engine_state();
  in.on_load = this->hub_->is_gen_on_load();
  in.new_poll = this->new_poll_.exchange(false);
  sensor::Sensor *freq = this->hub_->get_gen_frequency_sensor();
  in.frequency = (freq != nullptr && freq->has_state()) ? freq->state : NAN;
  in.exercise_unloaded = this->hub_->is_exercise_unloaded();
  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    const Charger &c = this->chargers_[i];
    CoreChargerIn &ci = in.chargers[i];
    ci.online = c.online->has_state() && c.online->state;
    ci.ac_known = c.ac_present != nullptr && c.ac_present->has_state();
    ci.ac_present = ci.ac_known && c.ac_present->state;
    ci.paused_known = c.paused_known;
    ci.paused = c.pause->state;
    ci.limit = c.limit->has_state() ? c.limit->state : NAN;
  }

  const CoreOut out = this->core_.tick(in);
  this->shed_.store(this->core_.is_shed());

  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    const Charger &c = this->chargers_[i];
    const LinkAction &a = out.actions[i];
    if (a.send_pause) {
      ESP_LOGI(TAG, "Charger %s: %s", c.name, a.pause_value ? "pause" : "release");
      if (a.pause_value)
        c.pause->turn_on();
      else
        c.pause->turn_off();
    }
    if (a.send_limit) {
      ESP_LOGI(TAG, "Charger %s: limit %.0f A", c.name, a.limit_value);
      c.limit->make_call().set_value(a.limit_value).perform();
    }
  }

  if (out.key != this->last_key_) {  // both point at string literals
    ESP_LOGI(TAG, "Status: %s", out.text);
    this->last_key_ = out.key;
  }
  this->save_if_changed_();
  this->build_json_(in, out);
}

void GensetCharger::save_if_changed_() {
  const SeqPersist p = this->core_.persist();
  Saved s{SAVED_MAGIC, uint8_t(this->core_.hold()), p.active, p.was_charging_mask,
          this->core_.has_max() ? this->core_.set_max() : NAN};
  if (memcmp(&s, &this->saved_, sizeof(s)) == 0)
    return;
  this->saved_ = s;
  this->pref_.save(&s);
}

static void json_number(std::string &out, const char *key, float v, const char *fmt) {
  out += ",\"";
  out += key;
  out += "\":";
  if (std::isnan(v)) {
    out += "null";
  } else {
    char buf[24];
    snprintf(buf, sizeof(buf), fmt, v);
    out += buf;
  }
}

static void json_text(std::string &out, const char *key, const text_sensor::TextSensor *s) {
  out += ",\"";
  out += key;
  out += "\":\"";
  if (s != nullptr && s->has_state()) {
    for (char ch : s->state) {
      if (ch == '"' || ch == '\\')
        out += '\\';
      if ((unsigned char) ch >= 0x20)
        out += ch;
    }
  }
  out += '"';
}

static float value_of(const sensor::Sensor *s) { return (s != nullptr && s->has_state()) ? s->state : NAN; }

void GensetCharger::build_json_(const CoreIn &in, const CoreOut &out) {
  std::string js;
  js.reserve(160 + 220 * this->cfg_.count);
  js += ",\"charger\":{\"status\":\"";
  js += out.key;
  js += "\",\"text\":\"";
  js += out.text;
  js += "\",\"hold\":";
  js += this->core_.hold() ? "true" : "false";
  const bool has_max = this->core_.has_max();
  const float set_max = has_max ? this->core_.set_max() : NAN;
  const float cur = has_max ? this->core_.current_limit() : NAN;
  json_number(js, "limit", set_max, "%.0f");
  json_number(js, "min", this->cfg_.min_current, "%.0f");
  json_number(js, "max", this->cfg_.max_current, "%.0f");
  json_number(js, "total", has_max ? set_max * this->cfg_.count : NAN, "%.0f");
  json_number(js, "reduced_to", (has_max && cur < set_max) ? cur : NAN, "%.0f");
  js += ",\"chargers\":[";
  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    const Charger &c = this->chargers_[i];
    const CoreChargerIn &ci = in.chargers[i];
    if (i)
      js += ',';
    js += "{\"name\":\"";
    js += c.name;
    js += "\",\"online\":";
    js += ci.online ? "true" : "false";
    js += ",\"ac\":";
    js += (!ci.ac_known || ci.ac_present) ? "true" : "false";
    js += ",\"paused\":";
    js += !ci.paused_known ? "null" : ci.paused ? "true" : "false";
    js += ",\"responding\":";
    js += out.responding[i] ? "true" : "false";
    json_text(js, "state", c.state);
    json_text(js, "hold_reason", c.hold_reason);
    json_text(js, "error", c.error);
    // A charger out of reach has no current readings, only old ones.
    json_number(js, "power", ci.online ? value_of(c.output_power) : NAN, "%.0f");
    json_number(js, "current", ci.online ? value_of(c.output_current) : NAN, "%.1f");
    json_number(js, "voltage", ci.online ? value_of(c.battery_voltage) : NAN, "%.2f");
    js += '}';
  }
  js += "]}";

  // The same, as a struct, for the touch panel.
  smartgen_hsc941::LoadView &v = this->view_;
  snprintf(v.key, sizeof(v.key), "%s", out.key);
  snprintf(v.text, sizeof(v.text), "%s", out.text);
  v.hold = this->core_.hold();
  v.limit = set_max;
  v.min = this->cfg_.min_current;
  v.max = this->cfg_.max_current;
  v.reduced_to = (has_max && cur < set_max) ? cur : NAN;
  v.voltage = NAN;
  v.count = this->cfg_.count;
  for (uint8_t i = 0; i < this->cfg_.count; i++) {
    const Charger &c = this->chargers_[i];
    const CoreChargerIn &ci = in.chargers[i];
    auto &it = v.items[i];
    const bool has_ac = !ci.ac_known || ci.ac_present;
    const auto text_of = [](const text_sensor::TextSensor *s) { return (s != nullptr && s->has_state()) ? s->state.c_str() : ""; };
    const char *err = text_of(c.error), *why = text_of(c.hold_reason), *state = text_of(c.state);
    snprintf(it.name, sizeof(it.name), "%s", c.name);
    it.ok = false;
    it.charging = false;
    if (!ci.online) {
      snprintf(it.note, sizeof(it.note), "offline");
    } else if (!has_ac) {
      snprintf(it.note, sizeof(it.note), "no AC");
    } else if (!out.responding[i]) {
      snprintf(it.note, sizeof(it.note), "not responding");
    } else if (err[0] != 0 && strcmp(err, "none") != 0) {
      snprintf(it.note, sizeof(it.note), "%s", err);
    } else {
      it.ok = true;
      if (!ci.paused_known) {
        it.note[0] = 0;
      } else if (ci.paused) {
        snprintf(it.note, sizeof(it.note), "%s", (why[0] != 0 && strcmp(why, "none") != 0) ? why : "paused");
      } else {
        it.charging = true;
        snprintf(it.note, sizeof(it.note), "%s", state[0] != 0 ? state : "charging");
        for (char *p = it.note; *p; p++) *p = (char) tolower((unsigned char) *p);
      }
    }
    const bool live = ci.online && has_ac;
    it.power = live ? value_of(c.output_power) : NAN;
    it.current = live ? value_of(c.output_current) : NAN;
    if (ci.online && std::isnan(v.voltage))
      v.voltage = value_of(c.battery_voltage);
  }
  this->have_view_ = true;

  if (xSemaphoreTake(this->json_mutex_, pdMS_TO_TICKS(20)) == pdTRUE) {
    this->json_.swap(js);
    xSemaphoreGive(this->json_mutex_);
  }
}

bool GensetCharger::get_view(smartgen_hsc941::LoadView *out) {
  if (!this->have_view_ || out == nullptr)
    return false;
  *out = this->view_;
  return true;
}

void GensetCharger::append_status_json(std::string &out) {
  if (this->json_mutex_ == nullptr)
    return;
  if (xSemaphoreTake(this->json_mutex_, pdMS_TO_TICKS(50)) == pdTRUE) {
    out += this->json_;
    xSemaphoreGive(this->json_mutex_);
  }
}

}  // namespace genset_charger
}  // namespace esphome
