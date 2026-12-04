#pragma once
#include <cmath>
namespace esphome { namespace sensor { class Sensor { public: float state{NAN}; bool has{false};
  bool has_state() const { return has; } void publish_state(float v) { state = v; has = true; } }; } }
