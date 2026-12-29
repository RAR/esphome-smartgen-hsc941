// Host test for the hub's TCP transports. Built and run by run.sh against
// fake_gateway.py; the ESP-IDF / ESPHome headers come from stubs/.
#define protected public
#include "smartgen_hsc941.h"
#include "speeduino_modbus.h"
#include "esp_timer.h"
#include <unistd.h>
#include <cassert>
using namespace esphome; using namespace esphome::smartgen_hsc941;
using namespace esphome::speeduino_modbus;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
int main(int argc, char **argv) {
  int port = atoi(argv[1]); bool rtu = argv[2][0] == 'r';
  SmartgenHSC941 hub; hub.set_host("127.0.0.1"); hub.set_port(port);
  hub.set_transport(rtu ? TRANSPORT_RTU_OVER_TCP : TRANSPORT_TCP); hub.set_tcp_response_timeout(1500);
  sensor::Sensor va, rpm, hours, pa; binary_sensor::BinarySensor alarm, warn, automode;
  hub.set_gen_voltage_a_sensor(&va); hub.set_engine_speed_sensor(&rpm); hub.set_engine_total_hours_sensor(&hours);
  hub.set_phase_a_active_power_sensor(&pa);
  hub.set_common_alarm_binary_sensor(&alarm); hub.set_common_warning_binary_sensor(&warn); hub.set_in_auto_mode_binary_sensor(&automode);
  // The ignition module at unit 2 shares the bus for the whole run, so every
  // hub check below also proves the second device does not disturb the first.
  SpeeduinoModbus ign; ign.set_hub(&hub); ign.set_address(2); ign.set_retry_interval(2500);
  sensor::Sensor irpm, icoolant, ibatt, iadv, idwell, iuptime, iruntime, iframes, iver;
  binary_sensor::BinarySensor iconn, irun, icrank, isync, icoolprot, ioilprot;
  ign.set_sensor(SENSOR_RPM, &irpm); ign.set_sensor(SENSOR_COOLANT_TEMPERATURE, &icoolant);
  ign.set_sensor(SENSOR_BATTERY_VOLTAGE, &ibatt); ign.set_sensor(SENSOR_IGNITION_ADVANCE, &iadv);
  ign.set_sensor(SENSOR_DWELL, &idwell); ign.set_sensor(SENSOR_UPTIME, &iuptime);
  ign.set_sensor(SENSOR_ENGINE_RUN_TIME, &iruntime); ign.set_sensor(SENSOR_BUS_FRAMES, &iframes);
  ign.set_map_version_sensor(&iver); ign.set_connected_binary_sensor(&iconn);
  ign.set_flag(FLAG_RUNNING, &irun); ign.set_flag(FLAG_CRANKING, &icrank); ign.set_flag(FLAG_FULL_SYNC, &isync);
  ign.set_flag(FLAG_COOLANT_PROTECTION, &icoolprot); ign.set_flag(FLAG_OIL_PROTECTION, &ioilprot);
  hub.register_bus_companion(&ign);
  auto poll = [&]() { hub.update(); hub.loop(); ign.loop(); };
  hub.setup(); ign.setup(); hub.dump_config(); ign.dump_config();
  CHECK(!ign.is_connected()); CHECK(std::string(ign.get_status_text()) == "Waiting for first reading");
  // 1: normal poll (server sends a stale-tid frame first in tcp mode)
  hub.update(); hub.loop();
  CHECK(hub.is_connected()); CHECK(va.state == 7 * 3); CHECK(rpm.state == 0x17 * 3);
  CHECK(hours.state == (float) ((0x2A * 3) * 65536 + 0x2B * 3)); CHECK(std::fabs(pa.state - 0x37 * 3 * 0.1f) < 0.01f);
  CHECK(alarm.state == true); CHECK(warn.state == false); CHECK(automode.state == (41 % 3 == 0));
  CHECK(hub.has_fresh_data()); CHECK(hub.get_link_error() == LINK_OK);
  // 1a: the same cycle read the ignition module
  ign.loop();
  CHECK(ign.is_connected()); CHECK(ign.has_fresh_data()); CHECK(iconn.state); CHECK(std::string(ign.get_status_text()).empty());
  CHECK(irpm.state == 1800); CHECK(icoolant.state == -10); CHECK(std::fabs(ibatt.state - 13.8f) < 0.01f);
  CHECK(iadv.state == -5); CHECK(std::fabs(idwell.state - 3.2f) < 0.001f);
  CHECK(iuptime.state == 65538); CHECK(iruntime.state == 600); CHECK(iframes.state == 1); CHECK(iver.state == 1);
  CHECK(irun.state); CHECK(!icrank.state); CHECK(isync.state); CHECK(icoolprot.state); CHECK(!ioilprot.state);
  CHECK(ign.get_value(SENSOR_MAP) == 98); CHECK(ign.get_flag(FLAG_RUNNING));
  { std::string js; hub.build_status_json(js);
    CHECK(js.find(",\"ignition\":{\"address\":2,\"connected\":true,\"fresh\":true,\"status\":\"\",\"rpm\":1800,") != std::string::npos);
    CHECK(js.find("\"coolant\":-10,") != std::string::npos); CHECK(js.find("\"uptime\":65538,") != std::string::npos);
    CHECK(js.find("\"flags\":{\"running\":true,\"cranking\":false,") != std::string::npos); CHECK(js.back() == '}'); }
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
  // Modbus TCP keeps the connection after one slow reply (a late one is told
  // apart by its transaction id); RTU-over-TCP has no ids and starts fresh.
  CHECK(!hub.write_coil(51, true)); CHECK(rtu ? hub.sock_ < 0 : hub.sock_ >= 0);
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
  // 6c: ignition module stops answering. The controller stays connected; the
  // module is reported gone after three misses and its readings are withdrawn.
  // The engine is running here: with it stopped, silence means "switched off" (6f2).
  CHECK(hub.write_coil(73, true)); poll();
  ign.loop(); CHECK(ign.has_fresh_data());  // take in the polls the steps above ran
  const float frames_before = iframes.state;
  CHECK(hub.write_coil(60, true));
  poll(); CHECK(ign.is_connected()); CHECK(!ign.has_fresh_data()); CHECK(hub.has_fresh_data());
  poll(); poll();
  CHECK(!ign.is_connected()); CHECK(!iconn.state); CHECK(std::isnan(irpm.state)); CHECK(!irun.has_state());
  CHECK(std::isnan(ign.get_value(SENSOR_RPM))); CHECK(!ign.get_flag(FLAG_RUNNING));
  CHECK(std::string(ign.get_status_text()) == (rtu ? "No reply from ignition module" : "Gateway up, ignition module silent"));
  CHECK(hub.has_fresh_data()); CHECK(hub.get_link_error() == LINK_OK); CHECK(va.state == 21);
  { std::string js; hub.build_status_json(js); CHECK(js.find("\"ignition\":{\"address\":2,\"connected\":false,\"fresh\":false,\"status\":\"") != std::string::npos);
    CHECK(js.find("\"rpm\"", js.find("\"ignition\"")) == std::string::npos); }
  // 6d: it is back, but a silent module is only asked again after the retry interval
  CHECK(hub.write_coil(62, true));
  poll(); CHECK(!ign.is_connected());
  usleep(2600000);
  poll(); CHECK(ign.is_connected()); CHECK(iconn.state); CHECK(irpm.state == 1800); CHECK(irun.has_state());
  CHECK(iframes.state == frames_before + 1);  // the skipped poll sent it nothing
  // 6e: a register map this code does not know is reported, not decoded
  CHECK(hub.write_coil(61, true)); poll();
  CHECK(!ign.is_connected()); CHECK(ign.is_map_unknown()); CHECK(iver.state == 2); CHECK(std::isnan(irpm.state));
  CHECK(std::string(ign.get_status_text()) == "Unknown register map");
  CHECK(hub.write_coil(62, true)); poll(); CHECK(ign.is_connected()); CHECK(!ign.is_map_unknown()); CHECK(irpm.state == 1800);
  // 6f: with the gateway answering for nobody, the module is not asked at all
  CHECK(hub.write_coil(54, true)); poll(); CHECK(!ign.has_fresh_data()); CHECK(hub.write_coil(53, true)); poll();
  CHECK(ign.has_fresh_data());
  // 6f2: the module has power only while the set runs. Silent with the engine
  // in Standby is "off", at once and without a fault; when the engine leaves
  // Standby it is asked again on the next cycle, not after the retry interval.
  CHECK(hub.write_coil(74, true)); CHECK(hub.write_coil(60, true));
  poll(); poll();  // the first poll hands over the result of the one before
  CHECK(!ign.is_connected()); CHECK(ign.is_powered_down()); CHECK(!iconn.state); CHECK(std::isnan(irpm.state));
  CHECK(std::string(ign.get_status_text()) == "Off while the engine is stopped");
  { std::string js; hub.build_status_json(js); CHECK(js.find("\"status\":\"Off while the engine is stopped\",\"off\":true}") != std::string::npos); }
  CHECK(hub.has_fresh_data());
  CHECK(hub.write_coil(73, true)); poll(); poll();  // engine starts, module still silent: not yet a fault
  CHECK(!ign.is_powered_down()); CHECK(!ign.is_connected()); CHECK(std::string(ign.get_status_text()) == "Waiting for first reading");
  CHECK(hub.write_coil(62, true)); poll(); poll();  // module comes up: read at once
  CHECK(ign.is_connected()); CHECK(irpm.state == 1800);
  // Standby again, module still answering (bench power): it is not asked at all
  const float frames_run = iframes.state;
  CHECK(hub.write_coil(74, true)); poll(); poll(); poll();
  CHECK(!ign.is_connected()); CHECK(ign.is_powered_down()); CHECK(std::isnan(irpm.state));
  CHECK(hub.write_coil(73, true)); poll(); poll();
  CHECK(ign.is_connected()); CHECK(iframes.state <= frames_run + 2);  // only these two polls reached it, none of the three in Standby
  CHECK(hub.write_coil(74, true)); poll(); poll(); CHECK(ign.is_powered_down());
  // 6g: settings. Cooling Time is read at 0x5A and written at 1015.
  { typedef SmartgenHSC941 H; H::ConfigWriteInfo wi;
    size_t n = 0; const H::ConfigRange *rg = H::config_ranges(&n); CHECK(n > 10);
    for (size_t i = 0; i < n; i++) { CHECK(rg[i].address >= 0x4B && rg[i].address <= 0xE9); CHECK(rg[i].min < rg[i].max); CHECK(rg[i].address != 0x9F); CHECK(rg[i].address != 0x94); CHECK(i == 0 || rg[i].address > rg[i - 1].address); }
    CHECK(hub.write_config_register(0x5A, 45, &wi) == H::CFG_WRITE_OK);
    CHECK(wi.old_value == 0x5A * 3); CHECK(wi.read_back == 45); CHECK(wi.echoed);
    CHECK(hub.read_config_block(cfg)); CHECK(cfg[0x5A - 0x42] == 45); CHECK(cfg[0x5B - 0x42] == 0x5B * 3);
    CHECK(hub.write_config_register(0x5A, 45, &wi) == H::CFG_WRITE_OK); CHECK(wi.old_value == 45);  // already there
    // refused before anything is sent
    CHECK(hub.write_config_register(0x9F, 2, &wi) == H::CFG_WRITE_NOT_WRITABLE);   // controller address
    CHECK(hub.write_config_register(0x4F, 5, &wi) == H::CFG_WRITE_NOT_WRITABLE);   // unidentified register
    CHECK(hub.write_config_register(0x94, 5, &wi) == H::CFG_WRITE_NOT_WRITABLE);   // password
    CHECK(hub.write_config_register(0xDC, 5, &wi) == H::CFG_WRITE_NOT_WRITABLE);   // oil pressure curve
    // custom temperature curve: asked for like any dangerous setting, and each
    // resistance must stay between its neighbours (the fake has 612, 615, ... 633)
    CHECK(hub.write_config_register(0xCD, 616, &wi) == H::CFG_WRITE_NOT_WRITABLE);
    CHECK(hub.write_config_register(0xCD, 620, &wi, true) == H::CFG_WRITE_CURVE_ORDER);
    CHECK(hub.write_config_register(0xCD, 611, &wi, true) == H::CFG_WRITE_CURVE_ORDER);
    CHECK(hub.read_config_block(cfg)); CHECK(cfg[0xCD - 0x42] == 615);  // nothing was sent
    CHECK(hub.write_config_register(0xCD, 618, &wi, true) == H::CFG_WRITE_OK); CHECK(wi.old_value == 615); CHECK(wi.read_back == 618);
    CHECK(hub.write_config_register(0xCC, 0, &wi, true) == H::CFG_WRITE_OK);       // the ends have one neighbour
    CHECK(hub.write_config_register(0xD3, 10000, &wi, true) == H::CFG_WRITE_OK);
    CHECK(hub.write_config_register(0xD3, 10001, &wi, true) == H::CFG_WRITE_OUT_OF_RANGE);
    CHECK(hub.write_config_register(0xD3, 600, &wi, true) == H::CFG_WRITE_CURVE_ORDER);
    CHECK(hub.write_config_register(0xD4, 140, &wi, true) == H::CFG_WRITE_OK);     // temperatures are free
    CHECK(hub.write_config_register(0xDB, 301, &wi, true) == H::CFG_WRITE_OUT_OF_RANGE);
    // dangerous settings need to be asked for
    CHECK(hub.write_config_register(0x6C, 1500, &wi) == H::CFG_WRITE_NOT_WRITABLE);
    CHECK(hub.write_config_register(0x6C, 1500, &wi, true) == H::CFG_WRITE_OK); CHECK(wi.read_back == 1500);
    CHECK(hub.write_config_register(0x6C, 6001, &wi, true) == H::CFG_WRITE_OUT_OF_RANGE);
    CHECK(hub.write_config_register(0x5A, 2, &wi) == H::CFG_WRITE_OUT_OF_RANGE);
    CHECK(hub.write_config_register(0x5A, 3601, &wi) == H::CFG_WRITE_OUT_OF_RANGE);
    CHECK(hub.write_coil(73, true));  // engine running
    CHECK(hub.write_config_register(0x5A, 50, &wi) == H::CFG_WRITE_NOT_STOPPED);
    CHECK(hub.write_coil(74, true));
    CHECK(hub.read_config_block(cfg)); CHECK(cfg[0x5A - 0x42] == 45);
    // applied without an acknowledgement: the read-back decides
    CHECK(hub.write_coil(70, true));
    CHECK(hub.write_config_register(0x5A, 50, &wi) == H::CFG_WRITE_OK); CHECK(!wi.echoed); CHECK(wi.old_value == 45); CHECK(wi.read_back == 50);
    // acknowledged but not applied
    CHECK(hub.write_coil(71, true));
    CHECK(hub.write_config_register(0x5A, 60, &wi) == H::CFG_WRITE_NOT_APPLIED); CHECK(wi.echoed); CHECK(wi.read_back == 50);
    CHECK(hub.write_coil(72, true));
    // controller not answering: nothing is sent
    CHECK(hub.write_coil(54, true));
    CHECK(hub.write_config_register(0x5A, 60, &wi) == H::CFG_WRITE_NO_LINK);
    CHECK(hub.write_coil(53, true));
    CHECK(hub.read_config_block(cfg)); CHECK(cfg[0x5A - 0x42] == 50);
    hub.update(); hub.loop(); CHECK(hub.has_fresh_data()); CHECK(va.state == 21); }
  // 6g2: Modbus TCP reconnects only after three reply timeouts in a row
  if (!rtu) {
    CHECK(hub.write_coil(1, true)); CHECK(hub.sock_ >= 0);
    CHECK(!hub.write_coil(51, true)); CHECK(hub.sock_ >= 0);
    CHECK(hub.write_coil(1, true));  // an answer in between resets the count
    CHECK(!hub.write_coil(51, true)); CHECK(!hub.write_coil(51, true)); CHECK(hub.sock_ >= 0);
    CHECK(!hub.write_coil(51, true)); CHECK(hub.sock_ < 0);
    CHECK(hub.write_coil(1, true));
  }
  // 6i: a load controller is asked to take the load off before a command that
  // moves the transfer switch or ends a run on load, and the command waits for
  // it, but never longer than SHED_WAIT_MS.
  { struct FakeLoad : LoadController {
      int asked = 0; int64_t t0 = 0; int after_ms = -1; bool shed = false;
      void request_shed() override { asked++; t0 = esp_timer_get_time(); }
      bool is_shed() override { return shed || (after_ms >= 0 && asked > 0 && (esp_timer_get_time() - t0) / 1000 >= after_ms); }
      void set_hold(bool) override {}
      void set_limit(float) override {}
    } load;
    // The host has no tasks: say the main loop is some other task, as it is
    // for the poll task and the HTTP task on the device.
    hub.main_task_ = (TaskHandle_t) 2;
    auto timed = [&](uint16_t coil) { int64_t a = esp_timer_get_time(); CHECK(hub.write_coil(coil, true)); return (int) ((esp_timer_get_time() - a) / 1000); };
    CHECK(hub.get_load_controller() == nullptr);
    CHECK(hub.write_coil(75, true)); CHECK(hub.write_coil(73, true)); poll();
    CHECK(hub.is_gen_on_load()); CHECK(hub.get_engine_state() == 9);
    CHECK(timed(1) < 500);                      // no controller registered: as before
    hub.set_load_controller(&load); CHECK(hub.get_load_controller() == &load);
    load.after_ms = 200; int t = timed(1);      // stop on load: waits for the shed
    CHECK(t >= 200 && t < 1000); CHECK(load.asked == 1);
    load.after_ms = -1; load.asked = 0; t = timed(1);  // charger never answers: sent anyway
    CHECK(t >= 3000 && t < 3500); CHECK(load.asked == 1);
    load.shed = true; CHECK(timed(3) < 500);    // already shed
    load.shed = false; load.after_ms = 200; load.asked = 0; hub.shed_timed_out_ = false;
    { int64_t a = esp_timer_get_time();         // the exercise abort: 5, 1, 3 wait once between them
      CHECK(hub.write_coil(5, true)); CHECK(hub.write_coil(1, true)); CHECK(hub.write_coil(3, true));
      t = (int) ((esp_timer_get_time() - a) / 1000); CHECK(t >= 200 && t < 1000); }
    load.after_ms = -1; load.asked = 0;
    { int64_t a = esp_timer_get_time();         // the same burst with a silent charger: one wait, not three
      CHECK(hub.write_coil(5, true)); CHECK(hub.write_coil(1, true)); CHECK(hub.write_coil(3, true));
      t = (int) ((esp_timer_get_time() - a) / 1000); CHECK(t >= 3000 && t < 3600); CHECK(load.asked == 3); }
    load.asked = 0;
    hub.main_task_ = nullptr;                   // called on the main loop itself: asked, but no wait
    CHECK(timed(1) < 500); CHECK(load.asked == 1);
    hub.main_task_ = (TaskHandle_t) 2;
    CHECK(hub.write_coil(76, true)); poll(); CHECK(!hub.is_gen_on_load());
    load.asked = 0; CHECK(timed(1) < 500); CHECK(timed(3) < 500); CHECK(load.asked == 0);  // not on load: nothing to shed
    CHECK(timed(0) < 500); CHECK(timed(4) < 500); CHECK(load.asked == 0);                  // start, manual: never
    load.shed = true; CHECK(timed(6) < 500); CHECK(load.asked == 1);                       // gen switch: always
    CHECK(timed(5) < 500); CHECK(load.asked == 2);
    CHECK(!hub.is_exercise_unloaded()); hub.set_exercise_unloaded(true); CHECK(hub.is_exercise_unloaded()); hub.set_exercise_unloaded(false);
    hub.set_load_controller(nullptr); hub.main_task_ = nullptr;
    CHECK(hub.write_coil(74, true)); poll(); CHECK(hub.get_engine_state() == 0); }
  // 6h: shutdown closes the connection and opens no new one
  CHECK(hub.sock_ >= 0); hub.on_shutdown(); CHECK(hub.sock_ < 0);
  CHECK(!hub.write_coil(0, true)); CHECK(hub.sock_ < 0);
  hub.shutting_down_ = false; CHECK(hub.write_coil(0, true));
  // 7: server gone -> 5 failed polls -> disconnected, stays disconnected past a uint8 wrap
  hub.write_coil(98, true);  // tells server to exit
  usleep(300000);
  for (int i = 0; i < 300; i++) { hub.update(); hub.loop(); if (i == 3) CHECK(hub.is_connected()); if (i == 4) CHECK(!hub.is_connected()); }
  CHECK(!hub.is_connected()); CHECK(!hub.is_online());
  CHECK(hub.get_link_error() == LINK_GATEWAY_UNREACHABLE);
  { std::string js; hub.build_status_json(js); CHECK(js.find("\"link_error\":\"Gateway unreachable\"") != std::string::npos); CHECK(js.find("\"online\":false") != std::string::npos); }
  printf(fails ? "FAILED %d\n" : "ALL PASSED\n", fails); return fails;
}
