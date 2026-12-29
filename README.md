# ESPHome SmartGen HSC941 Component

An [ESPHome](https://esphome.io/) external component for the **SmartGen HSC941** generator controller. Communicates over **Modbus RTU / RS485** using a custom implementation built directly on the ESP-IDF UART driver — no dependency on the ESPHome `modbus` component. It can also reach the controller over the network through a **Modbus TCP gateway or proxy** instead of a local RS485 port.

## Features

- **Full monitoring** of all HSC941 registers as defined in the official protocol manual
- **Remote control** via Modbus coil writes (start, stop, auto, manual, gen switch, fault reset)
- **Custom Modbus RTU** implementation using ESP-IDF `driver/uart.h` — avoids known reliability issues with the built-in ESPHome modbus stack
- **ESP32-S3** with built-in RS485 transceiver support
- Optional flow control pin for RS485 DE/RE direction control
- **Modbus TCP / RTU-over-TCP** transport for boards with no RS485 port, or to share the bus through a gateway or proxy
- Optional on-device **LVGL touch display** component (`smartgen_hsc941_display`, ESP32-P4)
- Optional **ignition module** readings (`speeduino_modbus`): a Speeduino module as a second Modbus device on the same bus
- Auto-detects communication failures and reports status in Home Assistant

## Screenshots

| Monitoring | Configuration |
|:-:|:-:|
| ![Monitoring](docs/monitoring.png) | ![Configuration](docs/configuration.png) |

| Controller Config | History |
|:-:|:-:|
| ![Controller Config](docs/controller-config.png) | ![History](docs/history.png) |

## Supported Hardware

- **Controller:** SmartGen HSC941 (firmware V1.0+)
- **MCU:** ESP32-S3 or ESP32-P4 (ESP-IDF framework)
- **Interface:** RS485 (half-duplex, 9600 baud, 8N1), or TCP to a Modbus gateway/proxy

### Recommended Board

[**Waveshare ESP32-S3-ETH-8DI-8RO**](https://devices.esphome.io/devices/waveshare-esp32-s3-eth-8di-8ro/) — an industrial ESP32-S3 board with everything needed out of the box:

- ESP32-S3-WROOM-1U-N16R8 (16 MB flash, 8 MB PSRAM)
- Isolated RS485 interface (GPIO17 TX / GPIO18 RX) — connects directly to the HSC941
- 8 optocoupler-isolated digital inputs + 8 relay outputs (10 A / 250 VAC)
- W5500 Ethernet (also available in PoE variant)
- I²C bus (GPIO42 SDA / GPIO41 SCL) with on-board TCA9554 I/O expander + PCF85063 RTC
- 7–36 V DC input or USB-C power
- Buzzer, RGB LED, ABS rail-mount enclosure

Also available as the PoE variant: **ESP32-S3-POE-ETH-8DI-8RO**. The same ESPHome configuration works for both.

## Installation

Add this repository as an external component in your ESPHome YAML:

```yaml
esp32:
  board: esp32-s3-devkitc-1
  flash_size: 16MB
  partitions: partitions.csv      # Custom partition table (included in repo)
  framework:
    type: esp-idf

psram:
  mode: octal
  speed: 80MHz

external_components:
  - source:
      type: git
      url: https://github.com/RAR/esphome-smartgen-hsc941
      ref: main
    components: [smartgen_hsc941, smartgen_hsc941_web]
```

> **Note:** The included `partitions.csv` provides a custom partition layout for 16 MB flash with dual OTA slots (2 MB each), NVS, and a 256 KB SPIFFS partition for event logging. Copy it into your ESPHome config directory next to your YAML file.

## Web Dashboard (Companion Component)

This repository also includes an optional **`smartgen_hsc941_web`** companion component that provides a live web-based dashboard for monitoring and controlling the generator directly from a browser — no Home Assistant required.

### Features

- Single-page dark-themed dashboard with responsive grid layout
- Live-updating sensor values (electrical, engine, power, runtime)
- Alarm/warning/shutdown status indicators with colour-coded dots
- Control buttons: Start, Stop, Auto, Manual, Gen ON, Gen OFF, Fault Reset
- REST API: `GET /api/status` (JSON), `POST /api/command` (coil writes)
- Built on ESP-IDF `esp_http_server` — no Arduino dependencies
- PSRAM-friendly: large allocations use SPIRAM via default allocator, dashboard HTML lives in flash `.rodata`

### Installation

Add both components in your external_components declaration:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/RAR/esphome-smartgen-hsc941
      ref: main
    components: [smartgen_hsc941, smartgen_hsc941_web]
```

### Configuration

```yaml
smartgen_hsc941_web:
  smartgen_hsc941_id: genset   # ID of the smartgen_hsc941 hub
  port: 80                     # HTTP port (default: 8080)
  single_phase: true           # Hide Phase B/C columns (default: false)
  pin_code: "1234"             # 4-digit UI lock for controls, client-side only (default: none)
  buzzer_pin: 46               # GPIO for alarm buzzer (default: none)
  language: en                 # UI language (default: en)

  # Fuel tracking
  tank_size: 325               # Tank capacity in gallons/litres (default: 0 = disabled)
  burn_rate_idle: 0.96         # Fuel consumption at idle (default: 0)
  burn_rate_full: 1.87         # Fuel consumption at full load (default: 0)
  fuel_type: propane           # diesel | propane | natural_gas | gasoline (default: diesel)
  fuel_unit: gph               # gph | lph (default: lph)
  fuel_level_id: propane_level # Sensor ID for fuel level gauge (default: none)

  # Ambient environment (extra sensors shown on dashboard)
  ambient_temp_id: amb_temp_value
  ambient_temp_name: "Ambient Temp"       # Display label (default: "Ambient Temp")
  ambient_humidity_id: amb_humidity_value
  ambient_humidity_name: "Humidity"        # Display label (default: "Humidity")

  # Mains power detection
  mains_sensor_id: mains_present          # Binary sensor for utility power (default: none)

  # Relay outputs (up to 8, exposed as toggles on the dashboard)
  relay_1_id: relay1
  relay_1_name: "Coolant Heater"
  relay_2_id: relay2
  relay_2_name: "Battery Charger"
  # relay_3_id .. relay_8_id / relay_3_name .. relay_8_name

  # Theming
  # css_url: ""                # External CSS URL (overrides built-in styles)
  # js_url: ""                 # External JS URL (overrides built-in script)
```

| Parameter | Required | Default | Description |
|-----------|----------|---------|-------------|
| `smartgen_hsc941_id` | **Yes** | — | ID of the `smartgen_hsc941` hub component |
| `port` | No | `8080` | TCP port for the web server |
| `single_phase` | No | `false` | Hide Phase B/C columns for single-phase generators |
| `pin_code` | No | `""` | 4-digit code for a **client-side UI lock** on engine controls (must be exactly 4 digits, or empty to disable). This is a convenience lock in the browser only — **not** authentication. Anyone with network access to the port can still issue commands via the REST API. |
| `allow_settings_write` | No | `false` | Lets the dashboard change controller settings (see [Changing Controller Settings](#changing-controller-settings)). The API has no authentication, so with this on anyone who can reach the device can change them |
| `settings_pin_code` | No | `""` | 4 to 8 digits, required for each change to a dangerous controller setting. Checked on the device. Must differ from `pin_code`; needs `allow_settings_write` |
| `buzzer_pin` | No | — | GPIO pin for alarm buzzer (0–48) |
| `language` | No | `en` | Dashboard UI language |
| `tank_size` | No | `0` | Fuel tank capacity (0 = fuel tracking disabled) |
| `burn_rate_idle` | No | `0` | Fuel consumption rate at idle |
| `burn_rate_full` | No | `0` | Fuel consumption rate at full load |
| `fuel_type` | No | `diesel` | Fuel type: `diesel`, `propane`, `natural_gas`, `gasoline` |
| `fuel_unit` | No | `lph` | Fuel measurement unit: `lph` (litres/hr) or `gph` (gallons/hr) |
| `fuel_level_id` | No | — | ID of a `sensor` providing fuel level percentage |
| `ambient_temp_id` | No | — | ID of a `sensor` providing ambient temperature |
| `ambient_temp_name` | No | `Ambient Temp` | Display label for ambient temperature |
| `ambient_humidity_id` | No | — | ID of a `sensor` providing ambient humidity |
| `ambient_humidity_name` | No | `Humidity` | Display label for ambient humidity |
| `mains_sensor_id` | No | — | ID of a `binary_sensor` detecting utility/mains power |
| `relay_N_id` | No | — | ID of a `switch` for relay N (1–8) |
| `relay_N_name` | No | `Relay N` | Display label for relay N on the dashboard |
| `css_url` | No | `""` | External CSS URL (overrides built-in styles) |
| `js_url` | No | `""` | External JS URL (overrides built-in script) |

### Usage

Once flashed, open `http://<device-ip>:8080` in a browser. The dashboard auto-refreshes every 2.5 seconds.

### API Endpoints

| Method | Path | Description |
|--------|------|-------------|
| `GET` | `/` | Dashboard HTML page |
| `GET` | `/api/status` | Full JSON status (sensors + binary sensors + connection state; `link_error` gives the reason when offline) |
| `POST` | `/api/command` | Send coil command. Body: `{"coil": N}` where N is 0,1,3,4,5,6,7 |
| `GET` | `/api/config` | Read the controller's settings table (registers 0x0042–0x00E9, raw values). With `allow_settings_write` it also lists the writable settings as `rw: [[address, min, max, dangerous], …]` |
| `POST` | `/api/charger` | Battery chargers (needs `genset_charger`, else 404). Body: `{"hold": true}`, `{"hold": false}` or `{"limit": N}` (A per charger; clamped to the component's range) |
| `POST` | `/api/config` | Change one setting. Body: `{"addr": N, "value": V}`, read address and raw register value, plus `"pin": "…"` for a dangerous setting. Answers 403 unless `allow_settings_write` is set |

**Coil command values:**

| Coil | Action |
|------|--------|
| 0 | Engine Start |
| 1 | Engine Stop |
| 3 | Auto Mode |
| 4 | Manual Mode |
| 5 | Gen Switch OFF |
| 6 | Gen Switch ON |
| 7 | Fault Reset |

## Touch Display (Companion Component)

`smartgen_hsc941_display` drives an LVGL touch UI (built with EEZ Studio) on an ESP32-P4 panel such as the Waveshare 10.1" (1024×600). It needs an `lvgl:` display and touchscreen configured in the same YAML.

```yaml
smartgen_hsc941_display:
  smartgen_hsc941_id: genset
  smartgen_hsc941_web_id: genset_web   # optional: event log, tank size, burn rate
  fuel_level_id: propane_level         # optional: fuel level sensor (percent)
  temperature_unit: F
  pressure_unit: psi
```

| Parameter | Default | Description |
|-----------|---------|-------------|
| `smartgen_hsc941_id` | — | **Required.** The hub to display |
| `smartgen_hsc941_web_id` | — | Web component, for the event log tab and fuel settings |
| `fuel_level_id` | web component's | Fuel level sensor in percent. With a tank size from the web component the Fuel reading shows the remaining quantity; otherwise it shows percent |
| `temperature_unit` | `C` | `C` or `F` |
| `pressure_unit` | `kpa` | `kpa`, `psi` or `bar` |
| `time_format` | `12` | `12` or `24` hour clock |
| `single_phase` | web component's, else `true` | Single/split-phase set: hides the L3 and L2–L3/L1–L3 panels |
| `voltage_gauge_source` | `auto` | Which voltage the large Voltage reading shows: `auto` (L1–L2 when single/split-phase, phase A otherwise), `line_to_neutral` or `line_to_line` |
| `voltage_gauge_min` / `voltage_gauge_max` | `200` / `280` | Expected voltage range. The midpoint is treated as nominal for the out-of-range colouring |
| `nominal_frequency` | `60` | `50` or `60` Hz |

Behaviour worth knowing:

- **Stale data is never shown.** Until the first successful poll, and whenever the controller stops answering, values show `--`, the control buttons are disabled and the header shows "Connecting" or the reason it is offline ("No gateway", "No controller", "No network", "Bad reply"). The full reason is shown in a toast when the link drops, and in the web dashboard's OFFLINE badge and event log.
- **Every control button asks for confirmation** (the prompt closes itself after 15 s), then a toast reports whether the controller accepted the command. Start and the transfer buttons are only enabled in Manual mode.
- **The Alarms list names each active shutdown and warning** straight from the controller's status coils, whether or not the matching binary sensor is configured in YAML.
- **Readings change colour out of range** (amber, then red): voltage ±5 % / ±10 % and frequency ±1 Hz / ±3 Hz of nominal while running, load ≥85 % / >100 %, fuel <25 % / <10 %, coolant ≥95 °C / ≥105 °C, oil pressure <150 kPa / <100 kPa while running, battery <12.0 V / <11.5 V or >15.5 V (doubled on 24 V systems).

### Changing Controller Settings

With `allow_settings_write: true` the Controller tab shows a **Change** button beside the settings that can be edited. A change is one Modbus write (FC06) followed by a read-back, and the page shows the value the controller reports afterwards.

- **What can be changed:** every setting whose register has been identified: the timers, electrical settings, shutdown and warning thresholds, battery thresholds, and aux input functions, delays and active states. Each value is checked against the range in the manual's Table 10, and settings with named choices get a dropdown.
- **Dangerous settings (marked ⚠):** Rated Speed, the governor/PID gains, the aux output functions, crank disconnect, Voltage Input Mode, the idle settings and the sensor types can stop the set from running or protecting itself when wrong. They need `settings_pin_code`, which is asked for on every change and checked on the device; it is never sent to the browser, unlike `pin_code`. Without it they stay locked. Five wrong PINs lock them for five minutes.
- **Custom temperature curve:** the eight resistance and eight temperature points (PIN-protected) have an **Edit curve** button that takes all 16 at once. The curve applies only while Water Temp Sensor Type is Custom Res. Resistances must rise from R1 to R8; a point that would break that order is refused. Confirmed on a real controller (software 17) on 2026-12-20.
- **Never writable:** the controller address, the controller password, and registers that are not identified yet (among them the oil pressure calibration curve and the current-transformer settings).
- **Only in standby:** the hub reads the engine state from the controller before every write and refuses unless it is Standby. The manual warns that changing settings on a running set can cause an alarm or a shutdown.
- **Read-back decides:** over RS485 the controller has been seen to apply a write without acknowledging it, so the hub waits up to 3 s for the acknowledgement and then trusts only the read-back.
- **Not yet known:** whether written values survive the controller losing power, and how writes behave once the controller's password is changed from the factory 1234. Tested against a simulated controller only.

Registers are read at 0x004B–0x00E9 and written at 1000–1158 (write register = read address + 925).

### Smooth scrolling

LVGL draws in software, so three settings in the device YAML decide whether swiping between tabs is smooth or jumpy:

```yaml
esp32:
  framework:
    type: esp-idf
    advanced:
      compiler_optimization: PERF   # -O2 instead of the default -Os; firmware grows by roughly 15 %

touchscreen:
  - platform: gt911
    update_interval: 16ms           # 50ms samples a drag only 20 times a second

lvgl:
  # no "rotation:" here
```

Leave `rotation:` out of `lvgl:` and mount the panel the right way up instead. ESPHome rotates every frame in software, and on the reference panel that was the largest single cost.

## Ignition Module (Companion Component)

`speeduino_modbus` reads a Speeduino ignition module as a second Modbus device on the same bus as the HSC941: the same RS485 line, or the same gateway. It needs the module firmware's read-only Modbus slave ([RAR/speeduino](https://github.com/RAR/speeduino), branch `modbus-rtu`). It only reads, and it is optional: without this block nothing changes.

> This has been tested against a simulated module only. No hardware has run it yet.

```yaml
speeduino_modbus:
  smartgen_hsc941_id: hub   # the hub whose bus the module shares
  address: 2                # the module's slave address, set in its tune (default 2)
  retry_interval: 30s       # how often to ask again once it has stopped answering (default 30s)

sensor:
  - platform: speeduino_modbus
    rpm:
      name: "Ignition RPM"
    battery_voltage:
      name: "Ignition Battery"

binary_sensor:
  - platform: speeduino_modbus
    connected:
      name: "Ignition Module Connected"
    full_sync:
      name: "Ignition Sync"
```

The module is read once per hub `update_interval`, after the controller's own poll, so it cannot delay the controller's readings. Its link state is separate from the HSC941's:

- After three missed reads `connected` turns off and the readings become unknown, so a stale RPM is never shown.
- A module that is not answering is then asked only every `retry_interval`, because each unanswered request costs a full reply timeout.
- The module has power only while the set is starting or running. While the controller reports Standby the module is not asked at all, and it is shown as **Off**, not as a fault: `connected` turns off and the readings become unknown at once, with no warning. This also holds for a module powered on a bench: it is read only once the controller leaves Standby. From then on it is asked on every cycle.
- If the module reports a register map version this component does not know, it logs an error and decodes nothing. `map_version` still shows the number.

| Sensor | Unit | Notes |
|---|---|---|
| `rpm` | RPM | |
| `map` | kPa | Manifold pressure |
| `barometer` | kPa | |
| `coolant_temperature` | °C | |
| `module_temperature` | °C | The board's own thermistor |
| `battery_voltage` | V | |
| `ignition_advance` | ° | |
| `dwell` | ms | |
| `sync_loss_count` | | |
| `engine_run_time` | s | Since the engine started; 0 when stopped |
| `uptime` | s | Diagnostic: since the module powered on |
| `loops_per_second` | | Diagnostic |
| `free_ram` | B | Diagnostic |
| `bus_frames`, `bus_replies`, `bus_exceptions` | | Diagnostic: the module's Modbus counters, each wraps at 65535 |
| `map_version` | | Diagnostic: register map version |

| Binary sensor | Meaning |
|---|---|
| `connected` | The module answers and its register map is known |
| `running`, `cranking` | Engine state as the module sees it |
| `full_sync`, `half_sync` | Trigger sync |
| `protection_active` | Any engine protection is active |
| `rpm_limit_protection`, `boost_protection`, `oil_protection`, `afr_protection`, `coolant_protection`, `io_error` | Which protection |
| `soft_limiter`, `second_spark_table`, `hardware_test_mode` | |

Every entry is optional.

With the web dashboard configured, an **Ignition Module** card appears on the Monitoring tab. It needs no entities: it reads the component directly, so it shows every reading above whether or not you gave it a sensor. The touch display does not show the module.

## Battery Chargers (Companion Component)

`genset_charger` is for a set whose load is battery chargers fed through a transfer switch that the HSC941 operates: from the house normally, from the generator when the controller reports *generator on load*. It shows the chargers on the web dashboard, gives you two controls (hold charging, and the maximum current per charger), and looks after the engine around a run:

- **On house power it does nothing.** The chargers stay as you, their own panel or Home Assistant set them.
- **Before the load moves to the generator** (engine state Warming Up or Wait On-load, or a *gen switch on* command sent through this firmware) it notes which chargers were charging and pauses them, so the switch moves unloaded.
- **On the generator**, with the engine in Running, it releases those chargers one after the other (`stagger_time` apart), so the load arrives in steps.
- **If the frequency sags** below `sag_frequency` on two polls in a row it cuts every charger's limit by 20 % of the set maximum; after a minute above `recover_frequency` it raises it again, one step at a time. The limit changes at most once every 30 s.
- **Before the load moves back** (*gen switch off*, *stop* or *auto* sent through this firmware: touch panel, web, Home Assistant button, exercise scheduler) the chargers are paused first. The command waits for them for at most 3 s and is then sent regardless.
- **Back on house power** each charger is put back in the pause state it was found in.

What it cannot do: a stop or transfer made on the controller's own keypad, a shutdown alarm, or the remote-start input dropping opens the switch under load. The component only tidies up afterwards. And the chargers are reached over whatever link you give it, so nothing protective depends on it; the controller's own shutdowns stay the protection.

On the touch panel the same controls are on a **Chargers** tab (shown only when `genset_charger` is configured): the first two chargers, the limit (a tap is 1 A, holding the button steps 5 A) and Hold / Release, each behind a confirmation.

The component does not know how the chargers are reached. You hand it ordinary ESPHome entities and back them with whatever the charger speaks (MQTT topics, a Modbus controller):

```yaml
genset_charger:
  smartgen_hsc941_id: genset
  chargers:                 # 1 to 4, in the order they are released
    - name: A
      pause_switch_id: charger_a_pause       # switch, on = paused
      current_limit_id: charger_a_limit      # number, A for the whole charger
      online_id: charger_a_online            # binary_sensor
      ac_present_id: charger_a_ac            # optional binary_sensor
      state_id: charger_a_state              # optional text_sensors, shown only
      hold_reason_id: charger_a_hold_reason
      error_id: charger_a_error
      output_power_id: charger_a_power       # optional sensors, shown only
      output_current_id: charger_a_current
      battery_voltage_id: charger_a_battery
```

| Option | Default | Description |
|---|---|---|
| `nominal_frequency` | `60` | 50 or 60 Hz; sets the two defaults below |
| `sag_frequency` | nominal − 1.5 | Below this on two polls in a row, the current is cut |
| `recover_frequency` | nominal − 0.5 | Above this for 60 s, the current is raised one step |
| `min_current` / `max_current` | `5` / `100` | Range of the limit, A per charger |
| `stagger_time` | `45s` | Wait between releasing one charger and the next |
| `link_loss_timeout` | `30s` | Controller unreachable this long while charging on the generator: pause |

Three things the entities must get right:

- **The pause switch must report what the charger reports**, not what was last asked for (`optimistic: false` on a template switch), and must have **`restore_mode: DISABLED`**. Any other restore mode sends a command at every boot, and "off" releases the charger.
- **`online` must go false when the link to the charger is lost**, including the link in between (with MQTT: set it false in `mqtt: on_disconnect:`). Otherwise old values are shown as current.
- **Commands should not be retained**, or the charger replays an old one when it restarts.

A command counts only once the charger reports the new value back. Unanswered, it is sent again after 5 s, three times, then every 30 s with "Charger not responding" on the card. A pause made somewhere else during a generator run is treated as a hold (the panel never resumes over it); the set maximum follows what the chargers report when it is changed elsewhere.

It needs the hub's `gen_frequency` sensor for the sag handling, and the `gen_on_load` status must follow the real transfer switch: until the HSC941 operates the switch, the flag never turns on and nothing is released on the generator. Before relying on it, start the set each way you will use and check the engine state reaches Running with *on load* set.

## Configuration

### Hub

```yaml
smartgen_hsc941:
  id: genset
  address: 1              # Modbus slave address (1-247, default: 1)
  baud_rate: 9600          # Must match controller (default: 9600)
  tx_pin: GPIO17           # RS485 TX pin
  rx_pin: GPIO18           # RS485 RX pin
  # flow_control_pin: GPIO8  # Optional: DE/RE pin for RS485 transceiver
  uart_num: 1              # ESP32 UART number (0-2, default: 1)
  update_interval: 5s      # Polling interval (default: 5s)
```

| Parameter | Required | Default | Description |
|-----------|----------|---------|-------------|
| `address` | No | `1` | Modbus slave address (unit ID) of the HSC941 |
| `update_interval` | No | `5s` | How often to poll the controller |
| **RS485 (UART)** | | | |
| `tx_pin` | **Yes** | — | GPIO pin for RS485 TX |
| `rx_pin` | **Yes** | — | GPIO pin for RS485 RX |
| `baud_rate` | No | `9600` | Serial baud rate (must match controller) |
| `flow_control_pin` | No | — | GPIO pin for RS485 DE/RE direction control |
| `rs485_hw_mode` | No | `false` | Use the UART's RS485 half-duplex mode and pull up RX. Needed on boards whose transceiver switches direction automatically (e.g. Waveshare ESP32-P4 panels) |
| `uart_num` | No | `1` | ESP32 UART peripheral number (0, 1, or 2) |
| **TCP gateway** | | | |
| `host` | **Yes** | — | IP address or hostname of the Modbus gateway/proxy. Replaces all the UART options |
| `port` | No | `502` | TCP port of the gateway |
| `protocol` | No | `tcp` | `tcp` = Modbus TCP (MBAP header, no CRC). `rtu_over_tcp` = raw Modbus RTU frames with CRC, for transparent serial-to-TCP bridges |

Use either the UART options or `host` — not both.

#### Connecting through a Modbus TCP gateway

Instead of wiring RS485 to the ESP32, the hub can talk to a Modbus TCP gateway or proxy that has the HSC941 on its serial side:

```yaml
smartgen_hsc941:
  id: genset
  address: 1              # Unit ID the gateway maps to the HSC941
  host: 192.168.1.50      # Gateway / proxy address
  port: 502               # Default: 502
  protocol: tcp           # tcp (default) or rtu_over_tcp
  update_interval: 5s
```

- Everything else — sensors, binary sensors, buttons, the web dashboard and the display — works unchanged.
- Pick `protocol` to match what the gateway speaks on its TCP side. Most gateways and proxies (and anything listening on port 502) speak Modbus TCP. A plain serial-to-Ethernet bridge in "transparent"/"raw" mode needs `rtu_over_tcp`.
- The connection is opened once the network is up, kept open between polls, and re-opened automatically if it drops. A response is given 1.5 s (the gateway's own serial timeout has to fit inside that).
- Prefer an IP address for `host`; `.local` (mDNS) names are not resolved.
- Only one master may talk on the RS485 bus at a time. If something else is already wired to the HSC941, put both behind a proxy that serialises requests rather than adding a second RS485 master.

### Sensors (Holding Registers — Function Code 03H)

All sensors are optional. Only include the ones you need.

```yaml
sensor:
  - platform: smartgen_hsc941
    smartgen_hsc941_id: genset

    # Generator Voltages
    gen_voltage_a:
      name: "Gen Voltage Phase A"
    gen_voltage_b:
      name: "Gen Voltage Phase B"
    gen_voltage_c:
      name: "Gen Voltage Phase C"
    gen_voltage_ab:
      name: "Gen Voltage AB"
    gen_voltage_bc:
      name: "Gen Voltage BC"
    gen_voltage_ca:
      name: "Gen Voltage CA"

    # Frequency
    gen_frequency:
      name: "Gen Frequency"

    # Phase Currents
    phase_a_current:
      name: "Gen Current Phase A"
    phase_b_current:
      name: "Gen Current Phase B"
    phase_c_current:
      name: "Gen Current Phase C"

    # Temperature & Pressure
    water_temperature:
      name: "Gen Coolant Temperature"
    water_temp_resistance:
      name: "Gen Coolant Temp Resistance"
    oil_pressure:
      name: "Gen Oil Pressure"
    oil_pressure_resistance:
      name: "Gen Oil Pressure Resistance"

    # Aux Sensor
    aux_sensor_1:
      name: "Gen Aux Sensor 1"
    aux_sensor_1_resistance:
      name: "Gen Aux Sensor 1 Resistance"

    # Engine
    engine_speed:
      name: "Gen Engine Speed"

    # Battery
    battery_voltage:
      name: "Gen Battery Voltage"
    charge_voltage:
      name: "Gen D+ Charge Voltage"

    # Controller Date/Time
    controller_year:
      name: "Gen Controller Year"
    controller_month:
      name: "Gen Controller Month"
    controller_day:
      name: "Gen Controller Day"
    controller_weekday:
      name: "Gen Controller Weekday"
    controller_hour:
      name: "Gen Controller Hour"
    controller_minute:
      name: "Gen Controller Minute"
    controller_second:
      name: "Gen Controller Second"

    # Engine Status
    engine_running_status:
      name: "Gen Engine Running Status"
    engine_delay:
      name: "Gen Engine Delay"
    auto_running_status:
      name: "Gen Auto Running Status"
    auto_delay:
      name: "Gen Auto Delay"

    # Accumulated Values
    engine_total_hours:
      name: "Gen Total Running Hours"
    engine_total_minutes:
      name: "Gen Running Minutes"
    engine_total_seconds:
      name: "Gen Running Seconds"
    total_start_times:
      name: "Gen Total Starts"
    total_energy:
      name: "Gen Total Energy"

    # Versions
    software_version:
      name: "Gen Software Version"
    hardware_version:
      name: "Gen Hardware Version"

    # Phase Angles
    phase_a_angle:
      name: "Gen Phase A Angle"
    phase_b_angle:
      name: "Gen Phase B Angle"
    phase_c_angle:
      name: "Gen Phase C Angle"

    # Power
    phase_a_active_power:
      name: "Gen Active Power Phase A"
    phase_b_active_power:
      name: "Gen Active Power Phase B"
    phase_c_active_power:
      name: "Gen Active Power Phase C"
    total_active_power:
      name: "Gen Total Active Power"
    reactive_power:
      name: "Gen Reactive Power"
    apparent_power:
      name: "Gen Apparent Power"
    power_factor:
      name: "Gen Power Factor"
    output_load_percent:
      name: "Gen Output Load"

    # Firmware Release Date
    release_year:
      name: "Gen Release Year"
    release_month:
      name: "Gen Release Month"
    release_day:
      name: "Gen Release Day"
```

#### Sensor Reference

| Key | Unit | Register | Ratio | Description |
|-----|------|----------|-------|-------------|
| `gen_voltage_a` | V | 0007 | 1 | Generator Phase A voltage |
| `gen_voltage_b` | V | 0008 | 1 | Generator Phase B voltage |
| `gen_voltage_c` | V | 0009 | 1 | Generator Phase C voltage |
| `gen_voltage_ab` | V | 0010 | 1 | Generator line voltage AB |
| `gen_voltage_bc` | V | 0011 | 1 | Generator line voltage BC |
| `gen_voltage_ca` | V | 0012 | 1 | Generator line voltage CA |
| `gen_frequency` | Hz | 0013 | 0.1 | Generator frequency (the protocol document says 0.01; a running set sends 599 for 59.9 Hz) |
| `phase_a_current` | A | 0014 | 0.1 | Phase A current |
| `phase_b_current` | A | 0015 | 0.1 | Phase B current |
| `phase_c_current` | A | 0016 | 0.1 | Phase C current |
| `water_temperature` | °C | 0017 | 1 | Coolant water temperature |
| `water_temp_resistance` | Ω | 0018 | 0.1 | Coolant temp sensor resistance |
| `oil_pressure` | kPa | 0019 | 1 | Engine oil pressure |
| `oil_pressure_resistance` | Ω | 0020 | 0.1 | Oil pressure sensor resistance |
| `aux_sensor_1` | — | 0021 | 1 | Auxiliary sensor 1 value |
| `aux_sensor_1_resistance` | Ω | 0022 | 0.1 | Auxiliary sensor 1 resistance |
| `engine_speed` | RPM | 0023 | 1 | Engine speed |
| `battery_voltage` | V | 0024 | 0.1 | Battery voltage |
| `charge_voltage` | V | 0025 | 0.1 | D+ charging voltage |
| `controller_year` | — | 0026 | 1 | Controller RTC year |
| `controller_month` | — | 0027 | 1 | Controller RTC month |
| `controller_day` | — | 0028 | 1 | Controller RTC day |
| `controller_weekday` | — | 0029 | — | Day of week (0=Sun, 1-6=Mon-Sat) |
| `controller_hour` | — | 0030 | 1 | Controller RTC hour |
| `controller_minute` | — | 0031 | 1 | Controller RTC minute |
| `controller_second` | — | 0032 | 1 | Controller RTC second |
| `engine_running_status` | — | 0034 | — | Engine state (see table below) |
| `engine_delay` | s | 0035 | 1 | Current state delay countdown |
| `auto_running_status` | — | 0036 | — | Auto mode state |
| `auto_delay` | s | 0037 | 1 | Auto mode delay countdown |
| `engine_total_hours` | h | 0042–0043 | 1 | Accumulated running hours (32-bit) |
| `engine_total_minutes` | min | 0044 | 1 | Running time minutes part |
| `engine_total_seconds` | s | 0045 | 1 | Running time seconds part |
| `total_start_times` | — | 0046–0047 | 1 | Accumulated start count (32-bit) |
| `total_energy` | kWh | 0048–0049 | 1 | Accumulated energy (32-bit) |
| `software_version` | — | 0050 | — | Controller software version |
| `hardware_version` | — | 0051 | — | Controller hardware version |
| `phase_a_angle` | ° | 0052 | 1 | Phase A angle (signed) |
| `phase_b_angle` | ° | 0053 | 1 | Phase B angle (signed) |
| `phase_c_angle` | ° | 0054 | 1 | Phase C angle (signed) |
| `phase_a_active_power` | kW | 0055 | 0.1 | Phase A active power (signed) |
| `phase_b_active_power` | kW | 0056 | 0.1 | Phase B active power (signed) |
| `phase_c_active_power` | kW | 0057 | 0.1 | Phase C active power (signed) |
| `total_active_power` | kW | 0058 | 0.1 | Total active power (signed) |
| `reactive_power` | kVAR | 0059 | 0.1 | Reactive power (signed) |
| `apparent_power` | kVA | 0060 | 0.1 | Apparent power (signed) |
| `power_factor` | — | 0061 | 0.01 | Power factor |
| `output_load_percent` | % | 0062 | 1 | Output load percentage |
| `release_year` | — | 0063 | 1 | Firmware release year |
| `release_month` | — | 0064 | 1 | Firmware release month |
| `release_day` | — | 0065 | 1 | Firmware release day |

#### Engine Running Status Values

| Value | State | Description |
|-------|-------|-------------|
| 0 | Standby | Engine idle, no active sequence |
| 1 | Preheat | Glow plug / intake heater active |
| 2 | Fuel Output | Fuel solenoid energized |
| 3 | Crank | Starter motor engaged |
| 4 | Crank Rest | Pause between crank attempts |
| 5 | Safety On Delay | Post-start safety delay |
| 6 | Start Idle | Low-idle warm-up |
| 7 | Warming Up | Engine warming up |
| 8 | Wait for On-load | Waiting to accept load |
| 9 | Normal Running | Engine running normally |
| 10 | Cooling | Cool-down period before stop |
| 11 | Stop Idle | Low-idle before shutdown |
| 12 | ETS | Energize-to-stop solenoid hold |
| 13 | Wait for Stop | Waiting for engine to stop |
| 14 | Stop Failure | Engine failed to stop |

### Binary Sensors (Coils — Function Code 01H)

All binary sensors are optional.

```yaml
binary_sensor:
  - platform: smartgen_hsc941
    smartgen_hsc941_id: genset

    # Summary Alarms
    common_alarm:
      name: "Gen Common Alarm"
    common_warning:
      name: "Gen Common Warning"
    common_shutdown:
      name: "Gen Common Shutdown"

    # Operating Mode
    gen_on_load:
      name: "Gen On Load"
    in_auto_mode:
      name: "Gen Auto Mode"
    in_manual_mode:
      name: "Gen Manual Mode"
    in_stop_mode:
      name: "Gen Stop Mode"

    # Emergency
    emergency_stop:
      name: "Gen Emergency Stop"
    emergency_stop_input:
      name: "Gen E-Stop Input"

    # Shutdown Alarms
    overspeed_shutdown:
      name: "Gen Overspeed Shutdown"
    underspeed_shutdown:
      name: "Gen Underspeed Shutdown"
    loss_speed_signal_shutdown:
      name: "Gen Loss Speed Signal Shutdown"
    gen_overfrequency_shutdown:
      name: "Gen Overfrequency Shutdown"
    gen_underfrequency_shutdown:
      name: "Gen Underfrequency Shutdown"
    gen_overvoltage_shutdown:
      name: "Gen Overvoltage Shutdown"
    gen_undervoltage_shutdown:
      name: "Gen Undervoltage Shutdown"
    gen_overcurrent_shutdown:
      name: "Gen Overcurrent Shutdown"
    crank_failure_shutdown:
      name: "Gen Crank Failure"
    no_gen_shutdown:
      name: "Gen No Gen Shutdown"
    external_shutdown_input:
      name: "Gen External Shutdown"

    # Input-based Shutdowns
    high_temp_shutdown_in:
      name: "Gen High Temp Shutdown (Input)"
    low_oil_pressure_shutdown_in:
      name: "Gen Low Oil Pressure Shutdown (Input)"
    low_fuel_level_shutdown_in:
      name: "Gen Low Fuel Shutdown (Input)"
    low_coolant_level_shutdown_in:
      name: "Gen Low Coolant Shutdown (Input)"
    low_engine_oil_level_shutdown_in:
      name: "Gen Low Engine Oil Level Shutdown (Input)"

    # Analog-derived Shutdowns
    high_temp_shutdown:
      name: "Gen High Temp Shutdown"
    low_oil_pressure_shutdown:
      name: "Gen Low Oil Pressure Shutdown"

    # Sensor Open Shutdowns
    temp_sensor_open_shutdown:
      name: "Gen Temp Sensor Open Shutdown"
    oil_pressure_sensor_open_shutdown:
      name: "Gen OP Sensor Open Shutdown"
    aux_sensor_open_shutdown:
      name: "Gen Aux Sensor Open Shutdown"
    aux_sensor_shutdown:
      name: "Gen Aux Sensor Shutdown"

    # Warnings
    high_temp_warning_in:
      name: "Gen High Temp Warning (Input)"
    low_oil_pressure_warning_in:
      name: "Gen Low Oil Pressure Warning (Input)"
    stop_failure_warning:
      name: "Gen Stop Failure Warning"
    low_fuel_level_warning_in:
      name: "Gen Low Fuel Warning (Input)"
    charging_failure_warning:
      name: "Gen Charging Failure Warning"
    battery_undervoltage_warning:
      name: "Gen Battery Undervoltage Warning"
    battery_overvoltage_warning:
      name: "Gen Battery Overvoltage Warning"
    external_warning_input:
      name: "Gen External Warning"
    loss_speed_signal_warning:
      name: "Gen Loss Speed Signal Warning"
    low_coolant_level_warning_in:
      name: "Gen Low Coolant Warning (Input)"

    # Analog-derived Warnings
    high_temp_warning:
      name: "Gen High Temp Warning"
    low_oil_pressure_warning:
      name: "Gen Low Oil Pressure Warning"

    # Sensor Open Warnings
    temp_sensor_open_warning:
      name: "Gen Temp Sensor Open Warning"
    oil_pressure_sensor_open_warning:
      name: "Gen OP Sensor Open Warning"
    aux_sensor_open_warning:
      name: "Gen Aux Sensor Open Warning"
    aux_sensor_warning:
      name: "Gen Aux Sensor Warning"

    # Auxiliary Inputs
    aux_input_1:
      name: "Gen Aux Input 1"
    aux_input_2:
      name: "Gen Aux Input 2"
    aux_input_3:
      name: "Gen Aux Input 3"
    aux_input_4:
      name: "Gen Aux Input 4"
    aux_input_5:
      name: "Gen Aux Input 5"
    aux_input_6:
      name: "Gen Aux Input 6"

    # Relay Output Status
    start_relay_output:
      name: "Gen Start Relay"
    fuel_relay_output:
      name: "Gen Fuel Relay"
    aux_output_1:
      name: "Gen Aux Output 1"
    aux_output_2:
      name: "Gen Aux Output 2"
    aux_output_3:
      name: "Gen Aux Output 3"
    aux_output_4:
      name: "Gen Aux Output 4"
```

#### Binary Sensor Reference

| Key | Coil Address | Description |
|-----|-------------|-------------|
| `common_alarm` | 0000 | Any alarm active |
| `common_warning` | 0001 | Any warning active |
| `common_shutdown` | 0002 | Any shutdown active |
| `gen_on_load` | 0007 | Generator supplying load |
| `emergency_stop` | 0008 | Emergency stop active |
| `overspeed_shutdown` | 0009 | Engine overspeed |
| `underspeed_shutdown` | 0010 | Engine underspeed |
| `loss_speed_signal_shutdown` | 0011 | Speed sensor signal lost |
| `gen_overfrequency_shutdown` | 0012 | Generator overfrequency |
| `gen_underfrequency_shutdown` | 0013 | Generator underfrequency |
| `gen_overvoltage_shutdown` | 0014 | Generator overvoltage |
| `gen_undervoltage_shutdown` | 0015 | Generator undervoltage |
| `gen_overcurrent_shutdown` | 0016 | Generator overcurrent |
| `crank_failure_shutdown` | 0017 | Failed to start (crank) |
| `high_temp_shutdown_in` | 0018 | High temperature (digital input) |
| `low_oil_pressure_shutdown_in` | 0019 | Low oil pressure (digital input) |
| `no_gen_shutdown` | 0020 | No generator output detected |
| `external_shutdown_input` | 0021 | External shutdown input active |
| `low_fuel_level_shutdown_in` | 0022 | Low fuel level (digital input) |
| `low_coolant_level_shutdown_in` | 0023 | Low coolant level (digital input) |
| `high_temp_warning_in` | 0024 | High temperature warning (digital input) |
| `low_oil_pressure_warning_in` | 0025 | Low oil pressure warning (digital input) |
| `stop_failure_warning` | 0027 | Engine failed to stop |
| `low_fuel_level_warning_in` | 0028 | Low fuel level warning (digital input) |
| `charging_failure_warning` | 0029 | Battery charging failure |
| `battery_undervoltage_warning` | 0030 | Battery voltage too low |
| `battery_overvoltage_warning` | 0031 | Battery voltage too high |
| `external_warning_input` | 0032 | External warning input active |
| `loss_speed_signal_warning` | 0033 | Speed sensor signal lost (warning) |
| `low_coolant_level_warning_in` | 0034 | Low coolant level warning (digital input) |
| `temp_sensor_open_warning` | 0035 | Temperature sensor open circuit |
| `oil_pressure_sensor_open_warning` | 0036 | Oil pressure sensor open circuit |
| `aux_sensor_open_warning` | 0037 | Aux sensor open circuit |
| `aux_sensor_warning` | 0038 | Aux sensor value warning |
| `aux_sensor_shutdown` | 0040 | Aux sensor value shutdown |
| `in_auto_mode` | 0041 | Controller in auto mode |
| `in_manual_mode` | 0042 | Controller in manual mode |
| `in_stop_mode` | 0043 | Controller in stop mode |
| `temp_sensor_open_shutdown` | 0044 | Temperature sensor open shutdown |
| `oil_pressure_sensor_open_shutdown` | 0045 | Oil pressure sensor open shutdown |
| `low_engine_oil_level_shutdown_in` | 0046 | Low engine oil level (digital input) |
| `aux_sensor_open_shutdown` | 0047 | Aux sensor open circuit shutdown |
| `emergency_stop_input` | 0048 | E-stop input state |
| `aux_input_1` | 0049 | Auxiliary input 1 |
| `aux_input_2` | 0050 | Auxiliary input 2 |
| `aux_input_3` | 0051 | Auxiliary input 3 |
| `aux_input_4` | 0052 | Auxiliary input 4 |
| `aux_input_5` | 0053 | Auxiliary input 5 |
| `aux_input_6` | 0054 | Auxiliary input 6 |
| `start_relay_output` | 0056 | Start relay energized |
| `fuel_relay_output` | 0057 | Fuel relay energized |
| `aux_output_1` | 0058 | Auxiliary output 1 active |
| `aux_output_2` | 0059 | Auxiliary output 2 active |
| `aux_output_3` | 0060 | Auxiliary output 3 active |
| `aux_output_4` | 0061 | Auxiliary output 4 active |
| `high_temp_shutdown` | 0064 | High temperature shutdown (analog) |
| `low_oil_pressure_shutdown` | 0065 | Low oil pressure shutdown (analog) |
| `high_temp_warning` | 0080 | High temperature warning (analog) |
| `low_oil_pressure_warning` | 0081 | Low oil pressure warning (analog) |

### Control Buttons (Write Coil — Function Code 05H)

Remote control buttons for the generator. All are optional.

```yaml
button:
  - platform: smartgen_hsc941
    smartgen_hsc941_id: genset
    engine_start:
      name: "Gen Engine Start"
    engine_stop:
      name: "Gen Engine Stop"
    engine_auto:
      name: "Gen Set Auto Mode"
    engine_manual:
      name: "Gen Set Manual Mode"
    gen_switch_on:
      name: "Gen Switch On"
    gen_switch_off:
      name: "Gen Switch Off"
    fault_reset:
      name: "Gen Fault Reset"
```

| Key | Coil Address | Description |
|-----|-------------|-------------|
| `engine_start` | 0000 | Start the engine |
| `engine_stop` | 0001 | Stop the engine |
| `engine_auto` | 0003 | Switch to auto mode |
| `engine_manual` | 0004 | Switch to manual mode |
| `gen_switch_off` | 0005 | Open generator breaker |
| `gen_switch_on` | 0006 | Close generator breaker |
| `fault_reset` | 0007 | Reset active faults |

> **Note:** Remote commands are sent as a standard Modbus FC05 "coil ON" write (value `0xFF00`). The protocol manual's text says `FFFFH`, but the CRC in its own example frame only matches `FF00`. Each button press sends a single write command. `fault_reset` (coil 7) is not listed in the protocol manual's remote-control table.

## Wiring

Connect the ESP32-S3 RS485 interface to the HSC941 controller's RS485 port:

```
ESP32-S3          RS485 Transceiver          HSC941
─────────         ─────────────────          ──────
GPIO17 (TX) ───── DI
GPIO18 (RX) ───── RO
                  A ────────────────────────── A
                  B ────────────────────────── B
                  GND ──────────────────────── GND
```

- If your RS485 transceiver requires manual direction control, connect the DE/RE pin and set `flow_control_pin` in the configuration.
- If your transceiver has automatic direction control, omit `flow_control_pin`.
- Two 120Ω termination resistors may be needed at each end of the RS485 bus depending on cable length and environment.

## Communication Details

- **Protocol:** Modbus RTU (or Modbus TCP / RTU-over-TCP via a gateway)
- **Default baud rate:** 9600
- **Frame format:** 8 data bits, no parity, 1 stop bit (8N1)
- **Error checking:** CRC-16 (polynomial 0xA001)
- **Max slaves on bus:** 32

The component reads all data in two efficient requests per update cycle:
1. **88 coils** (addresses 0–87) via Function Code 01H — all alarms, warnings, shutdowns, mode status, I/O
2. **59 holding registers** (addresses 0x0007–0x0041) via Function Code 03H — all analog measurements

## License

See [LICENSE](LICENSE) for details.
