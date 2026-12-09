import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_PORT
from esphome.components.esp32 import include_builtin_idf_component

CODEOWNERS = ["@rar"]
DEPENDENCIES = ["smartgen_hsc941", "network", "esp32"]
# smartgen_hsc941_web.h includes switch.h even when no relay is configured
AUTO_LOAD = ["switch"]

CONF_SMARTGEN_ID = "smartgen_hsc941_id"
CONF_CSS_URL = "css_url"
CONF_JS_URL = "js_url"
CONF_AMBIENT_TEMP_ID = "ambient_temp_id"
CONF_AMBIENT_TEMP_NAME = "ambient_temp_name"
CONF_AMBIENT_HUMIDITY_ID = "ambient_humidity_id"
CONF_AMBIENT_HUMIDITY_NAME = "ambient_humidity_name"
CONF_SINGLE_PHASE = "single_phase"
CONF_TANK_SIZE = "tank_size"
CONF_BURN_RATE_IDLE = "burn_rate_idle"
CONF_BURN_RATE_FULL = "burn_rate_full"
CONF_FUEL_TYPE = "fuel_type"
CONF_FUEL_UNIT = "fuel_unit"
CONF_LANGUAGE = "language"
CONF_MAINS_SENSOR_ID = "mains_sensor_id"
CONF_FUEL_LEVEL_ID = "fuel_level_id"
CONF_BUZZER_PIN = "buzzer_pin"
CONF_PIN_CODE = "pin_code"
CONF_ALLOW_SETTINGS_WRITE = "allow_settings_write"
CONF_SETTINGS_PIN_CODE = "settings_pin_code"
CONF_RELAY_IDS = [f"relay_{i}_id" for i in range(1, 9)]
CONF_RELAY_NAMES = [f"relay_{i}_name" for i in range(1, 9)]

smartgen_hsc941_web_ns = cg.esphome_ns.namespace("smartgen_hsc941_web")
SmartgenHSC941Web = smartgen_hsc941_web_ns.class_("SmartgenHSC941Web", cg.Component)


def _validate_settings_pin_code(value):
    # Checked on the device for every change to a dangerous controller setting;
    # never sent to the browser. Empty leaves those settings read-only.
    value = cv.string(value)
    if value == "":
        return value
    if not 4 <= len(value) <= 8 or not value.isdigit():
        raise cv.Invalid("settings_pin_code must be 4 to 8 digits (or empty)")
    return value


def _validate_settings(config):
    pin = config[CONF_SETTINGS_PIN_CODE]
    if pin and not config[CONF_ALLOW_SETTINGS_WRITE]:
        raise cv.Invalid("settings_pin_code needs allow_settings_write: true")
    if pin and pin == config[CONF_PIN_CODE]:
        raise cv.Invalid(
            "settings_pin_code must differ from pin_code: pin_code is sent to the browser, so it protects nothing"
        )
    return config


def _validate_pin_code(value):
    # Empty/unset disables the UI lock; otherwise it must be exactly 4 digits.
    # The JS treats a 4-digit value as enabled and interpolates it into a
    # <script> block, so constraining the character set also removes any
    # injection risk. This is a client-side UI lock only, not authentication.
    value = cv.string(value)
    if value == "":
        return value
    if len(value) != 4 or not value.isdigit():
        raise cv.Invalid("pin_code must be exactly 4 digits (or empty to disable)")
    return value

# Import parent component and ESPHome base types
from ..smartgen_hsc941 import SmartgenHSC941

sensor_ns = cg.esphome_ns.namespace("sensor")
Sensor = sensor_ns.class_("Sensor")
switch_ns = cg.esphome_ns.namespace("switch_")
Switch = switch_ns.class_("Switch")
binary_sensor_ns = cg.esphome_ns.namespace("binary_sensor")
BinarySensor = binary_sensor_ns.class_("BinarySensor")

schema = {
    cv.GenerateID(): cv.declare_id(SmartgenHSC941Web),
    cv.Required(CONF_SMARTGEN_ID): cv.use_id(SmartgenHSC941),
    cv.Optional(CONF_PORT, default=8080): cv.port,
    cv.Optional(CONF_CSS_URL, default=""): cv.string,
    cv.Optional(CONF_JS_URL, default=""): cv.string,
    cv.Optional(CONF_SINGLE_PHASE, default=False): cv.boolean,
    cv.Optional(CONF_TANK_SIZE, default=0): cv.float_,
    cv.Optional(CONF_BURN_RATE_IDLE, default=0): cv.float_,
    cv.Optional(CONF_BURN_RATE_FULL, default=0): cv.float_,
    cv.Optional(CONF_FUEL_TYPE, default="diesel"): cv.one_of("diesel", "propane", "natural_gas", "gasoline", lower=True),
    cv.Optional(CONF_FUEL_UNIT, default="lph"): cv.one_of("lph", "gph", lower=True),
    cv.Optional(CONF_LANGUAGE, default="en"): cv.string,
    cv.Optional(CONF_MAINS_SENSOR_ID): cv.use_id(BinarySensor),
    cv.Optional(CONF_FUEL_LEVEL_ID): cv.use_id(Sensor),
    cv.Optional(CONF_BUZZER_PIN): cv.int_range(min=0, max=48),
    cv.Optional(CONF_PIN_CODE, default=""): _validate_pin_code,
    cv.Optional(CONF_ALLOW_SETTINGS_WRITE, default=False): cv.boolean,
    cv.Optional(CONF_SETTINGS_PIN_CODE, default=""): _validate_settings_pin_code,
    cv.Optional(CONF_AMBIENT_TEMP_ID): cv.use_id(Sensor),
    cv.Optional(CONF_AMBIENT_TEMP_NAME, default="Ambient Temp"): cv.string,
    cv.Optional(CONF_AMBIENT_HUMIDITY_ID): cv.use_id(Sensor),
    cv.Optional(CONF_AMBIENT_HUMIDITY_NAME, default="Humidity"): cv.string,
}

# Add relay_1_id .. relay_8_id and relay_1_name .. relay_8_name
for i in range(8):
    schema[cv.Optional(CONF_RELAY_IDS[i])] = cv.use_id(Switch)
    schema[cv.Optional(CONF_RELAY_NAMES[i], default=f"Relay {i + 1}")] = cv.string

CONFIG_SCHEMA = cv.All(cv.Schema(schema).extend(cv.COMPONENT_SCHEMA), _validate_settings)


async def to_code(config):
    # Re-enable SPIFFS IDF component (excluded by default in ESPHome)
    include_builtin_idf_component("spiffs")

    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    parent = await cg.get_variable(config[CONF_SMARTGEN_ID])
    cg.add(var.set_controller(parent))
    cg.add(var.set_port(config[CONF_PORT]))

    if config[CONF_CSS_URL]:
        cg.add(var.set_css_url(config[CONF_CSS_URL]))
    if config[CONF_JS_URL]:
        cg.add(var.set_js_url(config[CONF_JS_URL]))

    if config[CONF_SINGLE_PHASE]:
        cg.add(var.set_single_phase(True))

    if config[CONF_TANK_SIZE] > 0:
        cg.add(var.set_tank_size(config[CONF_TANK_SIZE]))
    if config[CONF_BURN_RATE_IDLE] > 0:
        cg.add(var.set_burn_rate_idle(config[CONF_BURN_RATE_IDLE]))
    if config[CONF_BURN_RATE_FULL] > 0:
        cg.add(var.set_burn_rate_full(config[CONF_BURN_RATE_FULL]))
    cg.add(var.set_fuel_type(config[CONF_FUEL_TYPE]))
    cg.add(var.set_fuel_unit(config[CONF_FUEL_UNIT]))
    if config[CONF_LANGUAGE] != "en":
        cg.add(var.set_language(config[CONF_LANGUAGE]))

    if CONF_MAINS_SENSOR_ID in config:
        mains = await cg.get_variable(config[CONF_MAINS_SENSOR_ID])
        cg.add(var.set_mains_sensor(mains))

    if CONF_FUEL_LEVEL_ID in config:
        fuel_sens = await cg.get_variable(config[CONF_FUEL_LEVEL_ID])
        cg.add(var.set_fuel_level_sensor(fuel_sens))

    if CONF_BUZZER_PIN in config:
        cg.add(var.set_buzzer_pin(config[CONF_BUZZER_PIN]))

    if config[CONF_PIN_CODE]:
        cg.add(var.set_pin_code(config[CONF_PIN_CODE]))
    if config[CONF_ALLOW_SETTINGS_WRITE]:
        cg.add(var.set_allow_settings_write(True))
    if config[CONF_SETTINGS_PIN_CODE]:
        cg.add(var.set_settings_pin_code(config[CONF_SETTINGS_PIN_CODE]))

    if CONF_AMBIENT_TEMP_ID in config:
        sens = await cg.get_variable(config[CONF_AMBIENT_TEMP_ID])
        cg.add(var.set_ambient_temp_sensor(sens))
    cg.add(var.set_ambient_temp_name(config[CONF_AMBIENT_TEMP_NAME]))

    if CONF_AMBIENT_HUMIDITY_ID in config:
        hum = await cg.get_variable(config[CONF_AMBIENT_HUMIDITY_ID])
        cg.add(var.set_ambient_humidity_sensor(hum))
    cg.add(var.set_ambient_humidity_name(config[CONF_AMBIENT_HUMIDITY_NAME]))

    for i in range(8):
        if CONF_RELAY_IDS[i] in config:
            sw = await cg.get_variable(config[CONF_RELAY_IDS[i]])
            cg.add(var.set_relay(i, sw, config[CONF_RELAY_NAMES[i]]))
