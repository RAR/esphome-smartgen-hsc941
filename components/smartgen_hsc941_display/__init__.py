import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID
import os

CODEOWNERS = ["@rar"]
DEPENDENCIES = ["smartgen_hsc941", "lvgl"]

CONF_SMARTGEN_ID = "smartgen_hsc941_id"
CONF_WEB_ID = "smartgen_hsc941_web_id"
CONF_FUEL_SENSOR_ID = "fuel_level_id"

from esphome.components.smartgen_hsc941 import SmartgenHSC941
from esphome.components.smartgen_hsc941_web import SmartgenHSC941Web
from esphome.components import sensor

from esphome.components.lvgl.defines import add_lv_use, get_lv_fonts_used

smartgen_hsc941_display_ns = cg.esphome_ns.namespace("smartgen_hsc941_display")
SmartgenHSC941Display = smartgen_hsc941_display_ns.class_(
    "SmartgenHSC941Display", cg.Component
)

CONF_TEMPERATURE_UNIT = "temperature_unit"
CONF_PRESSURE_UNIT = "pressure_unit"
CONF_TIME_FORMAT = "time_format"
CONF_SINGLE_PHASE = "single_phase"
CONF_VOLTAGE_GAUGE_SOURCE = "voltage_gauge_source"
CONF_VOLTAGE_GAUGE_MIN = "voltage_gauge_min"
CONF_VOLTAGE_GAUGE_MAX = "voltage_gauge_max"
CONF_NOMINAL_FREQUENCY = "nominal_frequency"

PressureUnit = smartgen_hsc941_display_ns.enum("PressureUnit")
PRESSURE_UNITS = {
    "kpa": PressureUnit.PRESSURE_KPA,
    "psi": PressureUnit.PRESSURE_PSI,
    "bar": PressureUnit.PRESSURE_BAR,
}
VoltageSource = smartgen_hsc941_display_ns.enum("VoltageSource")
VOLTAGE_SOURCES = {
    # auto: line-to-line (L1-L2) on a single/split-phase set, phase A otherwise
    "auto": VoltageSource.VOLTAGE_SOURCE_AUTO,
    "line_to_neutral": VoltageSource.VOLTAGE_SOURCE_LINE_TO_NEUTRAL,
    "line_to_line": VoltageSource.VOLTAGE_SOURCE_LINE_TO_LINE,
}


def _validate_voltage_range(config):
    if config[CONF_VOLTAGE_GAUGE_MIN] >= config[CONF_VOLTAGE_GAUGE_MAX]:
        raise cv.Invalid(
            f"{CONF_VOLTAGE_GAUGE_MIN} must be below {CONF_VOLTAGE_GAUGE_MAX}"
        )
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SmartgenHSC941Display),
            cv.Required(CONF_SMARTGEN_ID): cv.use_id(SmartgenHSC941),
            cv.Optional(CONF_WEB_ID): cv.use_id(SmartgenHSC941Web),
            cv.Optional(CONF_FUEL_SENSOR_ID): cv.use_id(sensor.Sensor),
            cv.Optional(CONF_TEMPERATURE_UNIT, default="C"): cv.one_of(
                "C", "F", upper=True
            ),
            cv.Optional(CONF_PRESSURE_UNIT, default="kpa"): cv.enum(
                PRESSURE_UNITS, lower=True
            ),
            cv.Optional(CONF_TIME_FORMAT, default=12): cv.one_of(12, 24, int=True),
            # Defaults to the web component's single_phase setting when linked
            cv.Optional(CONF_SINGLE_PHASE): cv.boolean,
            cv.Optional(CONF_VOLTAGE_GAUGE_SOURCE, default="auto"): cv.enum(
                VOLTAGE_SOURCES, lower=True
            ),
            cv.Optional(CONF_VOLTAGE_GAUGE_MIN, default=200): cv.int_range(
                min=0, max=1000
            ),
            cv.Optional(CONF_VOLTAGE_GAUGE_MAX, default=280): cv.int_range(
                min=1, max=1000
            ),
            cv.Optional(CONF_NOMINAL_FREQUENCY, default=60): cv.one_of(
                50, 60, int=True
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _validate_voltage_range,
)


def _register_lvgl_requirements(config):
    # The EEZ Studio bridge (screens.cpp) needs these widgets/fonts in lv_conf.h.
    # Registration must happen once per compile run (the registries live in
    # CORE.data, cleared by CORE.reset()) and before lvgl's to_code() writes
    # lv_conf.h — final validation is the hook that satisfies both.
    add_lv_use("TABVIEW", "ARC", "BUTTON", "LABEL", "LINE", "BAR", "FLEX", "GRID")
    get_lv_fonts_used().update(
        {"montserrat_14", "montserrat_16", "montserrat_18", "montserrat_24", "montserrat_40"}
    )
    return config


FINAL_VALIDATE_SCHEMA = _register_lvgl_requirements


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    hub = await cg.get_variable(config[CONF_SMARTGEN_ID])
    cg.add(var.set_hub(hub))

    if CONF_WEB_ID in config:
        # Gates the web-component include and call sites in the C++ bridge, so
        # the display compiles without the web component's sources in the build
        cg.add_define("USE_SMARTGEN_HSC941_WEB")
        web = await cg.get_variable(config[CONF_WEB_ID])
        cg.add(var.set_web(web))

    cg.add(var.set_fahrenheit(config[CONF_TEMPERATURE_UNIT] == "F"))
    cg.add(var.set_pressure_unit(config[CONF_PRESSURE_UNIT]))
    cg.add(var.set_clock_24h(config[CONF_TIME_FORMAT] == 24))
    if CONF_SINGLE_PHASE in config:
        cg.add(var.set_single_phase(config[CONF_SINGLE_PHASE]))
    cg.add(var.set_voltage_source(config[CONF_VOLTAGE_GAUGE_SOURCE]))
    cg.add(
        var.set_voltage_range(
            config[CONF_VOLTAGE_GAUGE_MIN], config[CONF_VOLTAGE_GAUGE_MAX]
        )
    )
    cg.add(var.set_nominal_frequency(config[CONF_NOMINAL_FREQUENCY]))

    if CONF_FUEL_SENSOR_ID in config:
        fuel = await cg.get_variable(config[CONF_FUEL_SENSOR_ID])
        cg.add(var.set_fuel_sensor(fuel))
