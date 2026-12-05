// Host test for the hub's TCP transports. Built and run by run.sh against
// fake_gateway.py; the ESP-IDF / ESPHome headers come from stubs/.
#define protected public
#include "smartgen_hsc941.h"
#include <cassert>
using namespace esphome; using namespace esphome::smartgen_hsc941;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
int main(int argc, char **argv) {
  int port = atoi(argv[1]); bool rtu = argv[2][0] == 'r';
  SmartgenHSC941 hub; hub.set_host("127.0.0.1"); hub.set_port(port);
  hub.set_transport(rtu ? TRANSPORT_RTU_OVER_TCP : TRANSPORT_TCP);
  sensor::Sensor va, rpm, hours, pa; binary_sensor::BinarySensor alarm, warn, automode;
  hub.set_gen_voltage_a_sensor(&va); hub.set_engine_speed_sensor(&rpm); hub.set_engine_total_hours_sensor(&hours);
  hub.set_phase_a_active_power_sensor(&pa);
  hub.set_common_alarm_binary_sensor(&alarm); hub.set_common_warning_binary_sensor(&warn); hub.set_in_auto_mode_binary_sensor(&automode);
  hub.setup(); hub.dump_config();
  // 1: normal poll (server sends a stale-tid frame first in tcp mode)
  hub.update(); hub.loop();
  CHECK(hub.is_connected()); CHECK(va.state == 7 * 3); CHECK(rpm.state == 0x17 * 3);
  CHECK(hours.state == (float) ((0x2A * 3) * 65536 + 0x2B * 3)); CHECK(std::fabs(pa.state - 0x37 * 3 * 0.1f) < 0.01f);
  CHECK(alarm.state == true); CHECK(warn.state == false); CHECK(automode.state == (41 % 3 == 0));
  CHECK(hub.has_fresh_data()); CHECK(hub.get_link_error() == LINK_OK);
  { std::string js; hub.build_status_json(js); CHECK(js.find("\"link_error\":\"\"") != std::string::npos); CHECK(js.find("\"online\":true") != std::string::npos); }
  // 2: coil write echo
  CHECK(hub.write_coil(0, true)); CHECK(hub.write_coil(7, true));
  // 3: exception on write to coil 99
  CHECK(!hub.write_coil(99, true));
  // 4: config block (2 x 84 regs)
  uint16_t cfg[168]; CHECK(hub.read_config_block(cfg)); CHECK(cfg[0] == 0x42 * 3); CHECK(cfg[167] == (0x42 + 167) * 3);
  // 5: server drops the connection after coil 50 write; next transaction must reconnect
  hub.write_coil(50, true);
  va.state = 0; hub.update(); hub.loop(); CHECK(va.state == 21);
  // 6: coil 51 makes the server go silent for one request -> timeout, then recovery
  CHECK(!hub.write_coil(51, true)); CHECK(hub.sock_ < 0);
  CHECK(hub.write_coil(1, true));
  // 6a: gateway answers but its serial side is dead (exception 0x0B)
  CHECK(hub.write_coil(52, true)); hub.update(); hub.loop();
  CHECK(hub.get_link_error() == LINK_CONTROLLER_SILENT); CHECK(!hub.has_fresh_data());
  CHECK(hub.is_online());  // one miss is not a lost link yet
  CHECK(hub.write_coil(53, true)); hub.update(); hub.loop();
  CHECK(hub.get_link_error() == LINK_OK); CHECK(hub.has_fresh_data());
  // 6b: nothing answers the reads at all
  CHECK(hub.write_coil(54, true)); hub.update(); hub.loop();
  CHECK(hub.get_link_error() == (rtu ? LINK_NO_RESPONSE : LINK_GATEWAY_SILENT));
  CHECK(hub.write_coil(53, true)); hub.update(); hub.loop(); CHECK(hub.get_link_error() == LINK_OK);
  // 7: server gone -> 5 failed polls -> disconnected, stays disconnected past a uint8 wrap
  hub.write_coil(98, true);  // tells server to exit
  usleep(300000);
  for (int i = 0; i < 300; i++) { hub.update(); hub.loop(); if (i == 3) CHECK(hub.is_connected()); if (i == 4) CHECK(!hub.is_connected()); }
  CHECK(!hub.is_connected()); CHECK(!hub.is_online());
  CHECK(hub.get_link_error() == LINK_GATEWAY_UNREACHABLE);
  { std::string js; hub.build_status_json(js); CHECK(js.find("\"link_error\":\"Gateway unreachable\"") != std::string::npos); CHECK(js.find("\"online\":false") != std::string::npos); }
  printf(fails ? "FAILED %d\n" : "ALL PASSED\n", fails); return fails;
}
