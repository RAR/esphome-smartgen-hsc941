#pragma once
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <string>
namespace esphome {
namespace setup_priority { const float DATA = 600.0f; }
class Component { public:
  virtual ~Component() = default;
  virtual float get_setup_priority() const { return 0; } virtual void setup() {} virtual void loop() {} virtual void dump_config() {} virtual void on_shutdown() {}
  void mark_failed() { failed = true; }
  void status_set_warning(const char *) { warn = true; }
  void status_clear_warning() { warn = false; }
  bool status_has_warning() const { return warn; }
  bool failed{false}, warn{false};
};
class PollingComponent : public Component { public: virtual void update() {} };
}
#define LOG_UPDATE_INTERVAL(x)
