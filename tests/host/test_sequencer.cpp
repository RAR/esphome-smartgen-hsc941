// Host tests for the charger sequencing rule (components/genset_charger).
// No ESPHome, no hardware: the classes under test are plain C++.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "charge_sequencer.h"
#include "charger_link.h"
#include "charger_core.h"
#include <cstring>

using namespace esphome::genset_charger;

static const char *g_test = "";
#define CHECK(cond) \
  do { \
    if (!(cond)) { \
      printf("FAIL %s line %d: %s\n", g_test, __LINE__, #cond); \
      exit(1); \
    } \
  } while (0)

// One second per step; a hub poll every fifth step. Charger reports follow
// the sequencer's own commands, as a real charger's would.
struct Sim {
  ChargeSequencer s;
  SeqIn in{};
  SeqOut out{};
  int n{0};
  int runs[MAX_CHARGERS]{};  // RUN outputs seen per charger
  float last_limit{NAN};     // last non-NaN limit output
  int limits{0};
  explicit Sim(uint32_t start = 1000, uint8_t count = 2, float set_max = 75) {
    SeqConfig cfg;
    cfg.count = count;
    s.configure(cfg);
    s.set_max(set_max);
    in.now_ms = start;
    in.engine_state = 0;
    in.on_load = false;
    in.hub_fresh = true;
    in.frequency = 60.0f;
    in.exercise_unloaded = false;
    for (int i = 0; i < MAX_CHARGERS; i++) in.chargers[i] = {i < count, false};
    step();        // swallows the limit that set_max() emits
    limits = 0;
    last_limit = NAN;
  }
  void step() {
    in.new_poll = (n % 5) == 0;
    n++;
    out = s.tick(in);
    for (int i = 0; i < MAX_CHARGERS; i++) {
      if (out.pause[i] == Want::RUN) { in.chargers[i].paused = false; runs[i]++; }
      if (out.pause[i] == Want::PAUSE) in.chargers[i].paused = true;
    }
    if (!std::isnan(out.limit)) { last_limit = out.limit; limits++; }
    in.now_ms += 1000;
  }
  void run(int seconds) { for (int i = 0; i < seconds; i++) step(); }
  void state(int st, bool on_load) { in.engine_state = st; in.on_load = on_load; }
  // Start, warm up, transfer, and wait until both chargers are released.
  void to_charging() {
    state(7, false); run(5);
    state(9, true); run(50);
  }
};

static void house_left_alone() {
  g_test = __func__;
  Sim m;
  for (int i = 0; i < 120; i++) {
    m.step();
    CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
    CHECK(std::isnan(m.out.limit));
    CHECK(m.out.status == SeqStatus::HOUSE);
  }
}

static void auto_run_from(uint32_t start) {
  Sim m(start);
  m.state(7, false);
  m.step();
  CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
  CHECK(m.s.persist().active == 1 && m.s.persist().was_charging_mask == 0b11);
  CHECK(m.out.status == SeqStatus::PAUSED_FOR_TRANSFER);
  m.run(30);
  m.state(9, true);
  m.step();  // t = 0 of the release
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  CHECK(m.out.status == SeqStatus::STARTING);
  m.run(44);  // t = 44
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  CHECK(m.out.status == SeqStatus::STARTING);
  m.step();  // t = 45
  CHECK(m.out.pause[1] == Want::RUN);
  CHECK(m.out.status == SeqStatus::CHARGING);
  m.run(60);
  m.in.chargers[0].paused = m.in.chargers[1].paused = true;  // AC drops at the transfer back
  m.state(10, false);
  m.runs[0] = m.runs[1] = 0;
  m.step();
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::RUN);
  CHECK(m.s.persist().active == 0);
  m.run(30);
  CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
  CHECK(m.runs[0] == 1 && m.runs[1] == 1);
  CHECK(m.out.status == SeqStatus::HOUSE);
}
static void auto_run() { g_test = __func__; auto_run_from(1000); }
static void millis_wrap() { g_test = __func__; auto_run_from(0xFFFFFFFFu - 20000u); }

static void user_paused_stays_paused() {
  g_test = __func__;
  Sim m;
  m.in.chargers[1].paused = true;
  m.run(3);
  m.state(7, false); m.run(5);
  CHECK(m.s.persist().was_charging_mask == 0b01);
  m.state(9, true); m.run(120);
  CHECK(m.out.status == SeqStatus::CHARGING);
  m.state(10, false); m.run(30);
  m.state(0, false); m.run(30);
  CHECK(m.runs[1] == 0);
  CHECK(m.runs[0] >= 1);
  CHECK(m.in.chargers[1].paused);
}

static void keypad_transfer() {
  g_test = __func__;
  Sim m;
  m.state(9, true);  // no warm-up tick was seen
  m.step();
  CHECK(m.s.persist().active == 1 && m.s.persist().was_charging_mask == 0b11);
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  m.run(44);
  CHECK(m.out.pause[1] == Want::PAUSE);
  m.step();
  CHECK(m.out.pause[1] == Want::RUN);
}

static void manual_start_never_loaded() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(10);
  m.state(9, false);
  m.step();  // t = 0 in Running
  m.run(59);  // t = 59
  CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
  m.step();  // t = 60
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::RUN);
  CHECK(m.s.persist().active == 0);
  CHECK(m.out.status == SeqStatus::HOUSE);
  m.run(30);
  CHECK(m.out.pause[0] == Want::LEAVE);
}

static void exercise_unloaded_ignored() {
  g_test = __func__;
  Sim m;
  m.in.exercise_unloaded = true;
  const int states[] = {0, 7, 9, 10, 0};
  for (int st : states) {
    m.state(st, false);
    for (int i = 0; i < 90; i++) {
      m.step();
      CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
    }
  }
}

static void shed_request() {
  g_test = __func__;
  Sim m;
  m.to_charging();
  CHECK(m.out.status == SeqStatus::CHARGING);
  m.s.request_shed();
  m.step();
  CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
  CHECK(m.s.persist().active == 1 && m.s.persist().was_charging_mask == 0b11);
  // The stop that asked for the shed never took effect: charging resumes.
  m.run(70);
  CHECK(m.out.pause[0] == Want::RUN);
}

static void shed_on_house_before_gen_on() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(5);
  m.state(9, false); m.run(70);  // given back to the house
  CHECK(m.s.persist().active == 0);
  m.s.request_shed();  // gen switch on from the panel
  m.step();
  CHECK(m.s.persist().active == 1 && m.s.persist().was_charging_mask == 0b11);
  CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
  m.state(9, true);
  m.step();
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
}

static void shed_in_standby_does_nothing() {
  g_test = __func__;
  Sim m;
  m.s.request_shed();
  m.run(5);
  CHECK(m.out.pause[0] == Want::LEAVE && m.s.persist().active == 0);
}

static void hold() {
  g_test = __func__;
  {
    Sim m;
    m.to_charging();
    m.s.set_hold(true);
    m.step();
    CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
    CHECK(m.out.status == SeqStatus::HELD);
    m.run(100);
    CHECK(m.out.pause[0] == Want::PAUSE);
    m.s.set_hold(false);
    m.step();
    CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
    m.run(44);
    CHECK(m.out.pause[1] == Want::PAUSE);
    m.step();
    CHECK(m.out.pause[1] == Want::RUN);
    // A hold survives the trip back to the house.
    m.s.set_hold(true);
    m.run(3);
    m.runs[0] = m.runs[1] = 0;
    m.state(10, false); m.run(20);
    m.state(0, false); m.run(20);
    CHECK(m.runs[0] == 0 && m.runs[1] == 0);
    CHECK(m.out.status == SeqStatus::HELD);
  }
  {
    Sim m;  // on house power
    m.s.set_hold(true);
    m.step();
    CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
    CHECK(m.out.status == SeqStatus::HELD);
    m.step();
    CHECK(m.out.pause[0] == Want::LEAVE);  // asserted once, not fought over
    m.s.set_hold(false);
    m.step();
    CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::RUN);
    m.step();
    CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
    CHECK(m.out.status == SeqStatus::HOUSE);
  }
}

// Steps until a limit is output; returns the seconds it took, or -1.
static int until_limit(Sim &m, int max_seconds) {
  for (int i = 1; i <= max_seconds; i++) {
    m.step();
    if (!std::isnan(m.out.limit)) return i;
  }
  return -1;
}

static void sag_and_recover() {
  g_test = __func__;
  Sim m;
  m.to_charging();
  CHECK(m.limits == 0);
  while (m.n % 5 != 0) m.step();  // next step is a poll
  m.in.frequency = 58.4f;
  m.step();  // first sagging poll
  CHECK(std::isnan(m.out.limit));
  m.run(4);
  CHECK(m.limits == 0);
  m.step();  // second sagging poll in a row
  CHECK(m.out.limit == 60.0f);
  CHECK(m.out.status == SeqStatus::REDUCED);
  m.run(10);  // further sagging polls inside the 30 s rule
  CHECK(m.limits == 1);
  int t = until_limit(m, 40);
  CHECK(t >= 15 && t <= 20);  // 30 s after the first cut, on a poll
  CHECK(m.out.limit == 45.0f);
  m.in.frequency = 59.6f;
  t = until_limit(m, 100);
  CHECK(t >= 59 && t <= 61);
  CHECK(m.out.limit == 60.0f);
  t = until_limit(m, 100);
  CHECK(t >= 59 && t <= 61);
  CHECK(m.out.limit == 75.0f);
  CHECK(m.out.status == SeqStatus::CHARGING);
  CHECK(until_limit(m, 200) == -1);
}

static void sag_one_low_poll_is_ignored() {
  g_test = __func__;
  Sim m;
  m.to_charging();
  while (m.n % 5 != 0) m.step();
  m.in.frequency = 58.4f;
  m.run(5);  // exactly one poll sees it
  m.in.frequency = 60.0f;
  m.run(60);
  CHECK(m.limits == 0);
}

static void sag_floor() {
  g_test = __func__;
  Sim m(1000, 2, 6);
  m.to_charging();
  m.in.frequency = 58.0f;
  m.run(200);
  CHECK(m.last_limit == 5.0f);
  CHECK(m.limits == 1);
}

static void sag_blocks_stagger() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(5);
  m.state(9, true); m.run(30);
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  m.in.frequency = 58.4f;
  m.run(60);  // well past the 45 s stagger
  CHECK(m.out.pause[1] == Want::PAUSE);
  CHECK(m.runs[1] == 0);
  m.in.frequency = 60.0f;
  m.run(400);
  CHECK(m.out.pause[1] == Want::RUN);
  CHECK(m.out.status == SeqStatus::CHARGING);
}

static void leaving_generator_restores_limit() {
  g_test = __func__;
  Sim m;
  m.to_charging();
  m.in.frequency = 58.4f;
  m.run(12);
  CHECK(m.last_limit == 60.0f);
  m.in.frequency = 60.0f;
  m.limits = 0;
  m.state(10, false);
  m.step();
  CHECK(m.out.limit == 75.0f);
  m.run(100);
  CHECK(m.limits == 1);
}

static void link_loss() {
  g_test = __func__;
  Sim m;
  m.to_charging();
  m.in.hub_fresh = false;
  m.in.engine_state = -1;
  m.step();  // t = 0 stale
  m.run(29);  // t = 29
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::RUN);
  m.step();  // t = 30
  CHECK(m.out.pause[0] == Want::PAUSE && m.out.pause[1] == Want::PAUSE);
  CHECK(m.out.status == SeqStatus::LINK_LOST);
  m.in.hub_fresh = true;
  m.in.engine_state = 9;
  m.step();
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  m.run(45);
  CHECK(m.out.pause[1] == Want::RUN);
}

static void unusable_charger_skipped() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(5);
  m.in.chargers[0].usable = false;
  m.state(9, true);
  m.step();
  CHECK(m.out.pause[0] == Want::LEAVE);
  CHECK(m.out.pause[1] == Want::RUN);
}

static void on_load_bounce() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(5);
  m.state(9, true);
  m.step();  // t = 0
  m.run(9);  // t = 9
  m.in.on_load = false;
  m.step();  // t = 10
  CHECK(m.out.pause[0] == Want::RUN);
  m.in.on_load = true;
  m.run(34);  // t = 44
  CHECK(m.s.persist().was_charging_mask == 0b11);
  CHECK(m.out.pause[1] == Want::PAUSE);
  m.step();  // t = 45
  CHECK(m.out.pause[1] == Want::RUN);
  CHECK(m.runs[0] >= 1 && m.in.chargers[0].paused == false);
}

static void restart_mid_run() {
  g_test = __func__;
  Sim m;
  m.s.restore({1, 0b01});
  m.in.chargers[0].paused = m.in.chargers[1].paused = true;
  m.state(9, true);
  m.step();
  CHECK(m.out.pause[0] == Want::RUN);
  m.run(200);
  CHECK(m.runs[1] == 0);
  m.state(10, false); m.run(20);
  CHECK(m.runs[1] == 0);
  CHECK(m.s.persist().active == 0);
}

static void restart_before_first_poll_keeps_paused() {
  g_test = __func__;
  Sim m;
  m.s.restore({1, 0b11});
  m.in.chargers[0].paused = m.in.chargers[1].paused = true;
  m.in.hub_fresh = false;
  m.in.engine_state = -1;
  m.run(10);
  CHECK(m.runs[0] == 0 && m.runs[1] == 0);
  CHECK(m.s.persist().active == 1);
}

static void set_max_is_sent_once_and_clamped() {
  g_test = __func__;
  Sim m;
  m.s.set_max(80.4f);
  m.step();
  CHECK(m.out.limit == 80.0f);
  m.step();
  CHECK(std::isnan(m.out.limit));
  m.s.set_max(500);
  CHECK(m.s.set_max() == 100.0f);
  m.s.set_max(1);
  CHECK(m.s.set_max() == 5.0f);
}

// ---------------------------------------------------------------------------
// ChargerLink: one charger's commands, retries and outside changes
// ---------------------------------------------------------------------------
struct LinkSim {
  ChargerLink l;
  LinkReport r{true, true, false, 75};
  uint32_t now{0xFFFFFF00u};  // crosses the millis() wrap
  int pause_sends{0}, limit_sends{0};
  bool last_pause{false};
  float last_limit{NAN};
  bool obey{true};  // the charger does what it is told
  LinkAction step(uint32_t ms = 250) {
    LinkAction a = l.tick(now, r);
    if (a.send_pause) { pause_sends++; last_pause = a.pause_value; if (obey) r.paused = a.pause_value; }
    if (a.send_limit) { limit_sends++; last_limit = a.limit_value; if (obey) r.limit = a.limit_value; }
    now += ms;
    return a;
  }
  void run_ms(uint32_t ms) { for (uint32_t t = 0; t < ms; t += 250) step(); }
};

static void link_confirms() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.l.want_pause(true);
  LinkAction a = m.step();
  CHECK(a.send_pause && a.pause_value);
  m.run_ms(60000);
  CHECK(m.pause_sends == 1);
  CHECK(m.l.responding());
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
}

static void link_retries() {
  g_test = __func__;
  LinkSim m;
  m.obey = false;
  m.step();
  m.l.want_pause(true);
  uint32_t t0 = m.now;
  int seen = 0;
  uint32_t at[8] = {};
  while (m.now - t0 < 80000) {
    uint32_t t = m.now - t0;
    if (m.step().send_pause && seen < 8) at[seen++] = t;
    if (t == 16000) CHECK(m.l.responding());
    if (t == 21000) CHECK(!m.l.responding());
  }
  CHECK(seen == 6);
  CHECK(at[0] == 0 && at[1] == 5000 && at[2] == 10000 && at[3] == 15000);
  CHECK(at[4] == 45000 && at[5] == 75000);
  m.r.paused = true;  // it finally answers
  m.step();
  CHECK(m.l.responding());
}

static void link_offline() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.r.online = false;
  m.l.want_pause(true);
  m.run_ms(20000);
  CHECK(m.pause_sends == 0);
  CHECK(m.l.responding());
  m.r.online = true;
  CHECK(m.step().send_pause);
}

static void link_outside_pause() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.l.want_pause(false);
  m.run_ms(1000);
  m.l.clear_wants();
  m.r.paused = true;  // someone else paused it
  m.step();
  CHECK(m.l.take_outside(nullptr) == Outside::PAUSED);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  CHECK(m.pause_sends == 0);
  m.r.paused = false;
  m.step();
  CHECK(m.l.take_outside(nullptr) == Outside::RELEASED);
}

static void link_reasserts_a_wanted_pause() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.l.want_pause(true);
  m.run_ms(2000);
  CHECK(m.pause_sends == 1);
  m.r.paused = false;  // released from somewhere else
  m.l.want_pause(true);
  m.step();
  CHECK(m.l.take_outside(nullptr) == Outside::RELEASED);
  m.l.want_pause(true);  // the sequencer still wants it paused
  m.step();
  CHECK(m.pause_sends == 2 && m.r.paused);
}

static void link_outside_limit() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.r.limit = 60;
  m.step();
  float v = 0;
  CHECK(m.l.take_outside(&v) == Outside::LIMIT);
  CHECK(v == 60.0f);
  CHECK(m.l.take_outside(&v) == Outside::NONE);
}

static void link_late_answer_is_not_outside() {
  g_test = __func__;
  LinkSim m;
  m.obey = false;
  m.step();
  m.l.want_limit(60);
  m.run_ms(2000);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  m.r.limit = 60;
  m.run_ms(2000);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  CHECK(m.limit_sends == 1);
}

static void link_unknown_values() {
  g_test = __func__;
  LinkSim m;
  m.r = {true, false, false, NAN};
  m.l.clear_wants();
  m.run_ms(5000);
  CHECK(m.pause_sends == 0 && m.limit_sends == 0);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  m.r = {true, true, true, 75};  // first known values are the baseline
  m.run_ms(2000);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  CHECK(m.pause_sends == 0 && m.limit_sends == 0);
  // Values seen again after an outage are a new baseline too.
  m.r.online = false;
  m.step();
  m.r = {true, true, false, 40};
  m.run_ms(2000);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
}

static void link_same_limit_is_not_sent() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.l.want_limit(75.2f);
  m.run_ms(3000);
  CHECK(m.limit_sends == 0);
}

static void link_rapid_wants() {
  g_test = __func__;
  LinkSim m;
  m.step();
  m.l.want_limit(76); m.step();
  m.l.want_limit(77); m.step();
  m.l.want_limit(78); m.step();
  CHECK(m.limit_sends == 1);
  m.run_ms(3000);
  CHECK(m.limit_sends == 2);
  CHECK(m.last_limit == 78.0f && m.r.limit == 78.0f);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
}

// ---------------------------------------------------------------------------
// ChargerCore: the sequencer and the links together, as the component runs them
// ---------------------------------------------------------------------------
struct CoreSim {
  ChargerCore c;
  CoreIn in{};
  CoreOut out{};
  int n{0};
  int pause_sends[MAX_CHARGERS]{}, limit_sends[MAX_CHARGERS]{};
  bool obey{true};
  explicit CoreSim(bool known = true) {
    SeqConfig cfg;
    cfg.count = 2;
    c.configure(cfg);
    in.now_ms = 5000;
    in.engine_state = 0;
    in.hub_fresh = true;
    in.frequency = 60.0f;
    for (int i = 0; i < 2; i++) in.chargers[i] = {true, true, true, known, false, known ? 75.0f : NAN};
  }
  void step() {  // 250 ms, a hub poll every 5 s
    in.new_poll = (n % 20) == 0;
    n++;
    out = c.tick(in);
    for (int i = 0; i < 2; i++) {
      if (out.actions[i].send_pause) { pause_sends[i]++; if (obey) in.chargers[i].paused = out.actions[i].pause_value; }
      if (out.actions[i].send_limit) { limit_sends[i]++; if (obey) in.chargers[i].limit = out.actions[i].limit_value; }
    }
    in.now_ms += 250;
  }
  void run(int seconds) { for (int i = 0; i < seconds * 4; i++) step(); }
  void state(int st, bool on_load) { in.engine_state = st; in.on_load = on_load; }
  int sends() const { return pause_sends[0] + pause_sends[1] + limit_sends[0] + limit_sends[1]; }
  void to_charging() { state(7, false); run(5); state(9, true); run(50); }
};

static void status_priority() {
  g_test = __func__;
  CHECK(!strcmp(status_key(SeqStatus::CHARGING, true, true, true), "offline"));
  CHECK(!strcmp(status_key(SeqStatus::CHARGING, false, true, true), "no_response"));
  CHECK(!strcmp(status_key(SeqStatus::CHARGING, false, false, true), "no_ac"));
  CHECK(!strcmp(status_key(SeqStatus::HOUSE, false, false, false), "house"));
  CHECK(!strcmp(status_key(SeqStatus::PAUSED_FOR_TRANSFER, false, false, false), "transfer"));
  CHECK(!strcmp(status_key(SeqStatus::STARTING, false, false, false), "starting"));
  CHECK(!strcmp(status_key(SeqStatus::CHARGING, false, false, false), "charging"));
  CHECK(!strcmp(status_key(SeqStatus::REDUCED, false, false, false), "reduced"));
  CHECK(!strcmp(status_key(SeqStatus::HELD, false, false, false), "held"));
  CHECK(!strcmp(status_key(SeqStatus::LINK_LOST, false, false, false), "link_lost"));
}

static void step_clamps() {
  g_test = __func__;
  CHECK(step_limit(100, +1, 5, 100) == 100.0f);
  CHECK(step_limit(5, -1, 5, 100) == 5.0f);
  CHECK(step_limit(74.6f, +1, 5, 100) == 76.0f);
  CHECK(step_limit(50, -5, 5, 100) == 45.0f);
}

static void core_house_sends_nothing() {
  g_test = __func__;
  CoreSim m;
  m.run(120);
  CHECK(m.sends() == 0);
  CHECK(m.c.has_max() && m.c.set_max() == 75.0f);  // taken from the chargers, not sent to them
  CHECK(!strcmp(m.out.key, "house"));
  CHECK(!strcmp(m.out.text, "On house power"));
  CHECK(!m.c.is_shed());
}

static void core_unknown_values() {
  g_test = __func__;
  CoreSim m(false);
  for (int i = 0; i < 2; i++) m.in.chargers[i].paused_known = false;
  m.run(30);
  CHECK(m.sends() == 0);
  CHECK(!m.c.has_max());
  m.c.user_step(+1);  // nothing to step from yet
  m.run(5);
  CHECK(m.sends() == 0);
  m.state(7, false); m.run(5);  // not known to be charging: nothing to pause
  CHECK(m.sends() == 0);
}

static void core_different_limits_left_alone() {
  g_test = __func__;
  CoreSim m;
  m.in.chargers[1].limit = 50;
  m.run(30);
  CHECK(m.c.set_max() == 50.0f);  // the lower one
  CHECK(m.sends() == 0);
}

static void core_outside_limit_adopted() {
  g_test = __func__;
  CoreSim m;
  m.run(5);
  m.in.chargers[0].limit = 60;
  m.in.chargers[1].limit = 60;
  m.run(5);
  CHECK(m.c.set_max() == 60.0f);
  CHECK(m.sends() == 0);
}

static void core_user_limit() {
  g_test = __func__;
  CoreSim m;
  m.run(5);
  m.c.user_limit(80);
  m.run(5);
  CHECK(m.limit_sends[0] == 1 && m.limit_sends[1] == 1);
  CHECK(m.in.chargers[0].limit == 80.0f && m.in.chargers[1].limit == 80.0f);
  CHECK(m.c.set_max() == 80.0f);
  m.c.user_step(+1); m.step();
  m.c.user_step(+1); m.step();
  m.c.user_step(+1); m.step();
  m.run(10);
  CHECK(m.c.set_max() == 83.0f && m.in.chargers[1].limit == 83.0f);
  CHECK(m.limit_sends[0] <= 3);  // 80, then at most two more for three taps
  for (int i = 0; i < 40; i++) m.c.user_step(+1);
  CHECK(m.c.set_max() == 100.0f);
  m.run(10);
  CHECK(m.in.chargers[0].limit == 100.0f);
}

static void core_slow_charger_is_not_an_outside_change() {
  g_test = __func__;
  CoreSim m;
  m.run(5);
  m.obey = false;
  m.c.user_limit(80);
  m.run(3);  // commanded, not yet reported back
  CHECK(m.c.set_max() == 80.0f);
  m.in.chargers[0].limit = m.in.chargers[1].limit = 80;
  m.run(3);
  CHECK(m.c.set_max() == 80.0f);
}

static void core_run_and_shed() {
  g_test = __func__;
  CoreSim m;
  m.state(7, false); m.run(5);
  CHECK(m.in.chargers[0].paused && m.in.chargers[1].paused);
  CHECK(!strcmp(m.out.key, "transfer"));
  CHECK(m.c.is_shed());
  m.state(9, true); m.run(2);
  CHECK(!m.in.chargers[0].paused && m.in.chargers[1].paused);
  CHECK(!strcmp(m.out.key, "starting"));
  m.run(50);
  CHECK(!m.in.chargers[1].paused);
  CHECK(!strcmp(m.out.key, "charging"));
  CHECK(!m.c.is_shed());
  m.c.request_shed();
  m.run(1);
  CHECK(m.c.is_shed());
  CHECK(m.limit_sends[0] == 0 && m.limit_sends[1] == 0);
  m.state(10, false); m.run(5);
  CHECK(!m.in.chargers[0].paused && !m.in.chargers[1].paused);  // back as they were found
  CHECK(!strcmp(m.out.key, "house"));
}

static void core_offline_counts_as_shed() {
  g_test = __func__;
  CoreSim m;
  m.run(2);
  CHECK(!m.c.is_shed());
  m.in.chargers[0].online = false;
  m.in.chargers[1].paused = true;
  m.run(2);
  CHECK(m.c.is_shed());
  m.in.chargers[1].online = false;
  m.run(2);
  CHECK(m.c.is_shed());
  CHECK(!strcmp(m.out.key, "offline"));
  CHECK(!strcmp(m.out.text, "Charger offline"));
}

static void core_no_ac() {
  g_test = __func__;
  CoreSim m;
  m.in.chargers[0].ac_present = m.in.chargers[1].ac_present = false;
  m.run(2);
  CHECK(!strcmp(m.out.key, "no_ac"));
  CHECK(!strcmp(m.out.text, "No AC at charger"));
}

static void core_not_responding() {
  g_test = __func__;
  CoreSim m;
  m.run(2);
  m.obey = false;
  m.c.user_hold(true);
  m.run(25);
  CHECK(!strcmp(m.out.key, "no_response"));
  CHECK(!strcmp(m.out.text, "Charger not responding"));
  CHECK(!m.out.responding[0] && !m.out.responding[1]);
}

static void core_outside_pause_on_generator_is_a_hold() {
  g_test = __func__;
  CoreSim m;
  m.to_charging();
  m.in.chargers[0].paused = true;  // paused from Home Assistant
  m.run(2);
  CHECK(m.c.hold());
  CHECK(m.in.chargers[1].paused);  // the other one follows
  CHECK(!strcmp(m.out.key, "held"));
  CHECK(!strcmp(m.out.text, "Held, set elsewhere"));
  m.run(120);
  CHECK(m.in.chargers[0].paused && m.in.chargers[1].paused);  // never resumed over it
  m.c.user_hold(false);
  m.run(60);
  CHECK(!m.in.chargers[0].paused && !m.in.chargers[1].paused);
  CHECK(!strcmp(m.out.key, "charging"));
}

static void core_outside_release_clears_a_hold_on_generator() {
  g_test = __func__;
  CoreSim m;
  m.to_charging();
  m.c.user_hold(true);
  m.run(5);
  CHECK(!strcmp(m.out.text, "Held by you"));
  m.in.chargers[0].paused = false;  // released from Home Assistant
  m.run(60);
  CHECK(!m.c.hold());
  CHECK(!m.in.chargers[0].paused && !m.in.chargers[1].paused);
}

static void core_outside_release_before_transfer_is_paused_again() {
  g_test = __func__;
  CoreSim m;
  m.state(7, false); m.run(5);
  CHECK(m.pause_sends[0] == 1);
  m.in.chargers[0].paused = false;
  m.run(3);
  CHECK(m.in.chargers[0].paused && m.pause_sends[0] == 2);
  CHECK(!m.c.hold());
}

static void core_house_changes_are_not_fought() {
  g_test = __func__;
  CoreSim m;
  m.run(2);
  m.in.chargers[0].paused = true;  // paused from Home Assistant on house power
  m.run(30);
  CHECK(m.sends() == 0);
  CHECK(!m.c.hold());
  CHECK(!m.in.chargers[1].paused);
  // A hold of ours released elsewhere is dropped without touching the other charger.
  m.c.user_hold(true);
  m.run(3);
  CHECK(m.in.chargers[0].paused && m.in.chargers[1].paused);
  int before = m.sends();
  m.in.chargers[0].paused = false;
  m.run(30);
  CHECK(!m.c.hold());
  CHECK(m.in.chargers[1].paused);
  CHECK(m.sends() == before);
}

static void core_restart_while_reduced() {
  g_test = __func__;
  CoreSim m;
  m.in.chargers[0].limit = m.in.chargers[1].limit = 60;  // cut during a sag before the restart
  m.c.restore(false, 75, {1, 0b11});
  m.state(9, true);
  m.run(2);
  CHECK(m.c.set_max() == 75.0f);
  CHECK(m.c.current_limit() == 60.0f);
  CHECK(!strcmp(m.out.key, "reduced"));
  m.run(200);
  CHECK(m.in.chargers[0].limit == 75.0f && m.in.chargers[1].limit == 75.0f);
  CHECK(!strcmp(m.out.key, "charging"));
}

static void core_restore_hold() {
  g_test = __func__;
  CoreSim m;
  m.c.restore(true, 75, {0, 0});
  m.run(10);
  CHECK(m.c.hold());
  CHECK(m.sends() == 0);  // remembered, not re-sent on house power
  CHECK(!strcmp(m.out.key, "held"));
}

// ---------------------------------------------------------------------------
// Findings of the whole-change review
// ---------------------------------------------------------------------------
// House supply out: the chargers have no AC until the generator feeds them, so
// they are not there to be recorded when the run starts.
static void late_charger_is_sequenced() {
  g_test = __func__;
  Sim m;
  m.in.chargers[0].usable = m.in.chargers[1].usable = false;
  m.state(7, false); m.run(5);
  m.state(9, true); m.run(3);
  m.in.chargers[0].usable = m.in.chargers[1].usable = true;  // both power up, unpaused
  m.step();
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  CHECK(m.out.status == SeqStatus::STARTING);
  m.run(44);
  CHECK(m.runs[1] == 0);
  m.run(2);
  CHECK(m.out.pause[1] == Want::RUN && m.out.status == SeqStatus::CHARGING);
}
static void late_paused_charger_is_left() {
  g_test = __func__;
  Sim m;
  m.in.chargers[1].usable = false;
  m.in.chargers[1].paused = true;  // paused by its owner before it lost power
  m.state(7, false); m.run(5);
  m.state(9, true); m.run(3);
  m.in.chargers[1].usable = true;
  m.run(100);
  CHECK(m.runs[1] == 0 && m.in.chargers[1].paused);
  CHECK(m.out.pause[1] == Want::LEAVE);
}

static void release_on_generator_after_house_hold() {
  g_test = __func__;
  Sim m;
  m.s.set_hold(true); m.step();
  CHECK(m.in.chargers[0].paused && m.in.chargers[1].paused);
  m.state(7, false); m.run(5);
  m.state(9, true); m.run(10);
  CHECK(m.runs[0] == 0 && m.runs[1] == 0);
  m.s.set_hold(false); m.step();
  CHECK(m.out.pause[0] == Want::RUN && m.out.pause[1] == Want::PAUSE);
  m.run(46);
  CHECK(m.runs[1] > 0 && m.out.status == SeqStatus::CHARGING);
  m.state(10, false); m.run(5);
  CHECK(!m.in.chargers[0].paused && !m.in.chargers[1].paused);
}

// A stale "run in progress" from before a restart must not touch chargers
// that turn out to be on house power.
static void restart_with_link_down_sends_nothing() {
  g_test = __func__;
  Sim m;
  m.s.restore({1, 0b11});
  m.in.hub_fresh = false;
  m.in.engine_state = -1;
  for (int i = 0; i < 120; i++) {
    m.step();
    CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
  }
}
static void restart_into_standby_leaves_chargers() {
  g_test = __func__;
  Sim m;
  m.s.restore({1, 0b11});
  m.in.chargers[0].paused = m.in.chargers[1].paused = true;
  m.state(0, false);
  for (int i = 0; i < 20; i++) {
    m.step();
    CHECK(m.out.pause[0] == Want::LEAVE && m.out.pause[1] == Want::LEAVE);
  }
  CHECK(m.s.persist().active == 0);
  CHECK(m.out.status == SeqStatus::HOUSE);
}

static void no_release_on_stale_data() {
  g_test = __func__;
  Sim m;
  m.state(7, false); m.run(5);
  m.state(9, true); m.run(20);
  CHECK(m.runs[0] > 0 && m.runs[1] == 0);
  m.in.hub_fresh = false;  // 25 s of silence by the time B is due: not yet "link lost"
  m.run(30);
  CHECK(m.runs[1] == 0 && m.out.pause[1] == Want::PAUSE);
  m.in.hub_fresh = true;
  m.run(2);
  CHECK(m.runs[1] > 0);
}

// Hold, then release before the charger has answered the hold.
static void link_reversal_before_answer() {
  g_test = __func__;
  LinkSim m;
  m.obey = false;
  m.step();
  m.l.want_pause(true); m.step(); m.step();
  CHECK(m.pause_sends == 1 && m.last_pause);
  m.l.want_pause(false);
  m.run_ms(1500);
  CHECK(m.pause_sends == 2 && !m.last_pause);  // the release goes out too
  m.r.paused = true; m.step();                  // the charger answers the hold...
  m.r.paused = false; m.run_ms(8000);           // ...then the release
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
  CHECK(!m.last_pause && m.pause_sends <= 3);  // the release may be repeated, never the hold
  CHECK(m.l.responding());
}
static void link_reversal_lost_is_sent_again() {
  g_test = __func__;
  LinkSim m;
  m.obey = false;
  m.step();
  m.l.want_pause(true); m.step(); m.step();
  m.l.want_pause(false);
  m.run_ms(1500);
  m.r.paused = true;  // the hold landed, the release did not
  m.run_ms(3000);
  CHECK(m.pause_sends == 3 && !m.last_pause);
  CHECK(m.l.take_outside(nullptr) == Outside::NONE);
}

typedef void (*TestFn)();
static const TestFn REVIEW_TESTS[] = {late_charger_is_sequenced, late_paused_charger_is_left,
  release_on_generator_after_house_hold, restart_with_link_down_sends_nothing, restart_into_standby_leaves_chargers,
  no_release_on_stale_data, link_reversal_before_answer, link_reversal_lost_is_sent_again};

int main(int argc, char **argv) {
  if (argc > 1) {  // one review test alone
    REVIEW_TESTS[atoi(argv[1])]();
    printf("passed %s\n", g_test);
    return 0;
  }
  for (TestFn t : REVIEW_TESTS) t();
  status_priority();
  step_clamps();
  core_house_sends_nothing();
  core_unknown_values();
  core_different_limits_left_alone();
  core_outside_limit_adopted();
  core_user_limit();
  core_slow_charger_is_not_an_outside_change();
  core_run_and_shed();
  core_offline_counts_as_shed();
  core_no_ac();
  core_not_responding();
  core_outside_pause_on_generator_is_a_hold();
  core_outside_release_clears_a_hold_on_generator();
  core_outside_release_before_transfer_is_paused_again();
  core_house_changes_are_not_fought();
  core_restart_while_reduced();
  core_restore_hold();
  link_confirms();
  link_retries();
  link_offline();
  link_outside_pause();
  link_reasserts_a_wanted_pause();
  link_outside_limit();
  link_late_answer_is_not_outside();
  link_unknown_values();
  link_same_limit_is_not_sent();
  link_rapid_wants();
  house_left_alone();
  auto_run();
  millis_wrap();
  user_paused_stays_paused();
  keypad_transfer();
  manual_start_never_loaded();
  exercise_unloaded_ignored();
  shed_request();
  shed_on_house_before_gen_on();
  shed_in_standby_does_nothing();
  hold();
  sag_and_recover();
  sag_one_low_poll_is_ignored();
  sag_floor();
  sag_blocks_stagger();
  leaving_generator_restores_limit();
  link_loss();
  unusable_charger_skipped();
  on_load_bounce();
  restart_mid_run();
  restart_before_first_poll_keeps_paused();
  set_max_is_sent_once_and_clamped();
  printf("ALL PASSED\n");
  return 0;
}
