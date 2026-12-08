import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components.smartgen_hsc941 import SmartgenHSC941
from esphome.const import CONF_ADDRESS, CONF_ID

CODEOWNERS = ["@rar"]
DEPENDENCIES = ["smartgen_hsc941"]
AUTO_LOAD = ["sensor", "binary_sensor"]

CONF_SMARTGEN_ID = "smartgen_hsc941_id"
CONF_SPEEDUINO_MODBUS_ID = "speeduino_modbus_id"
CONF_RETRY_INTERVAL = "retry_interval"

speeduino_modbus_ns = cg.esphome_ns.namespace("speeduino_modbus")
SpeeduinoModbus = speeduino_modbus_ns.class_("SpeeduinoModbus", cg.Component)
SensorId = speeduino_modbus_ns.enum("SensorId")
FlagId = speeduino_modbus_ns.enum("FlagId")

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SpeeduinoModbus),
        # The hub whose bus (RS485 line or gateway) the module shares.
        cv.GenerateID(CONF_SMARTGEN_ID): cv.use_id(SmartgenHSC941),
        # The module's slave address: a setting in its tune.
        cv.Optional(CONF_ADDRESS, default=2): cv.int_range(min=1, max=247),
        # How often to ask again once the module has stopped answering.
        cv.Optional(
            CONF_RETRY_INTERVAL, default="30s"
        ): cv.positive_time_period_milliseconds,
    }
).extend(cv.COMPONENT_SCHEMA)


def _final_validate(config):
    hubs = fv.full_config.get().get("smartgen_hsc941", [])
    for hub in hubs:
        if (
            hub[CONF_ID] == config[CONF_SMARTGEN_ID]
            and hub[CONF_ADDRESS] == config[CONF_ADDRESS]
        ):
            raise cv.Invalid(
                f"address {config[CONF_ADDRESS]} is the HSC941's own address on "
                "this bus; the ignition module needs a different one",
                path=[CONF_ADDRESS],
            )
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    hub = await cg.get_variable(config[CONF_SMARTGEN_ID])
    cg.add(var.set_hub(hub))
    cg.add(var.set_address(config[CONF_ADDRESS]))
    cg.add(var.set_retry_interval(config[CONF_RETRY_INTERVAL]))
    # Registered here, before any setup() runs: the hub's poll task reads the
    # list once it is going.
    cg.add(hub.register_bus_companion(var))
