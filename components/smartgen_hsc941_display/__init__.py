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

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SmartgenHSC941Display),
        cv.Required(CONF_SMARTGEN_ID): cv.use_id(SmartgenHSC941),
        cv.Optional(CONF_WEB_ID): cv.use_id(SmartgenHSC941Web),
        cv.Optional(CONF_FUEL_SENSOR_ID): cv.use_id(sensor.Sensor),
    }
).extend(cv.COMPONENT_SCHEMA)


def _register_lvgl_requirements(config):
    # The EEZ Studio bridge (screens.cpp) needs these widgets/fonts in lv_conf.h.
    # Registration must happen once per compile run (the registries live in
    # CORE.data, cleared by CORE.reset()) and before lvgl's to_code() writes
    # lv_conf.h — final validation is the hook that satisfies both.
    add_lv_use("TABVIEW", "ARC", "BUTTON", "LABEL", "LINE", "BAR", "FLEX", "GRID")
    get_lv_fonts_used().update({"montserrat_16", "montserrat_18", "montserrat_40"})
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

    if CONF_FUEL_SENSOR_ID in config:
        fuel = await cg.get_variable(config[CONF_FUEL_SENSOR_ID])
        cg.add(var.set_fuel_sensor(fuel))
