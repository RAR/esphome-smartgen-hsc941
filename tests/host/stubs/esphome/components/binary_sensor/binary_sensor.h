#pragma once
namespace esphome { namespace binary_sensor { class BinarySensor { public: bool state{false}; bool has{false};
  bool has_state() const { return has; } void publish_state(bool v) { state = v; has = true; }
  void invalidate_state() { has = false; } }; } }
