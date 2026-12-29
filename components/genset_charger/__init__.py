import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, number, sensor, switch, text_sensor
from esphome.components.smartgen_hsc941 import SmartgenHSC941
from esphome.const import CONF_ID, CONF_NAME

CODEOWNERS = ["@rar"]
DEPENDENCIES = ["smartgen_hsc941"]
AUTO_LOAD = ["switch", "number", "binary_sensor", "sensor", "text_sensor"]

CONF_SMARTGEN_ID = "smartgen_hsc941_id"
CONF_NOMINAL_FREQUENCY = "nominal_frequency"
CONF_SAG_FREQUENCY = "sag_frequency"
CONF_RECOVER_FREQUENCY = "recover_frequency"
CONF_MIN_CURRENT = "min_current"
CONF_MAX_CURRENT = "max_current"
CONF_STAGGER_TIME = "stagger_time"
CONF_LINK_LOSS_TIMEOUT = "link_loss_timeout"
CONF_CHARGERS = "chargers"
CONF_PAUSE_SWITCH_ID = "pause_switch_id"
CONF_CURRENT_LIMIT_ID = "current_limit_id"
CONF_ONLINE_ID = "online_id"
CONF_AC_PRESENT_ID = "ac_present_id"
CONF_STATE_ID = "state_id"
CONF_HOLD_REASON_ID = "hold_reason_id"
CONF_ERROR_ID = "error_id"
CONF_OUTPUT_POWER_ID = "output_power_id"
CONF_OUTPUT_CURRENT_ID = "output_current_id"
CONF_BATTERY_VOLTAGE_ID = "battery_voltage_id"

MAX_CHARGERS = 4

genset_charger_ns = cg.esphome_ns.namespace("genset_charger")
GensetCharger = genset_charger_ns.class_("GensetCharger", cg.Component)

# One charger. The component knows nothing about how it is reached: it is
# handed ordinary entities, which the device YAML backs with whatever the
# charger speaks (MQTT topics, a Modbus controller, GPIO).
CHARGER_SCHEMA = cv.Schema(
    {
        # Shown on the dashboard and the panel.
        cv.Required(CONF_NAME): cv.All(cv.string_strict, cv.Length(min=1, max=7)),
        # On = the charger is paused. Its state must be what the charger
        # reports, not what was last asked for (no optimistic mode).
        cv.Required(CONF_PAUSE_SWITCH_ID): cv.use_id(switch.Switch),
        # The charger's maximum charge current in A, for the whole charger.
        cv.Required(CONF_CURRENT_LIMIT_ID): cv.use_id(number.Number),
        # Whether the charger can be reached at all.
        cv.Required(CONF_ONLINE_ID): cv.use_id(binary_sensor.BinarySensor),
        cv.Optional(CONF_AC_PRESENT_ID): cv.use_id(binary_sensor.BinarySensor),
        # Shown only.
        cv.Optional(CONF_STATE_ID): cv.use_id(text_sensor.TextSensor),
        cv.Optional(CONF_HOLD_REASON_ID): cv.use_id(text_sensor.TextSensor),
        cv.Optional(CONF_ERROR_ID): cv.use_id(text_sensor.TextSensor),
        cv.Optional(CONF_OUTPUT_POWER_ID): cv.use_id(sensor.Sensor),
        cv.Optional(CONF_OUTPUT_CURRENT_ID): cv.use_id(sensor.Sensor),
        cv.Optional(CONF_BATTERY_VOLTAGE_ID): cv.use_id(sensor.Sensor),
    }
)


def _validate(config):
    nominal = config[CONF_NOMINAL_FREQUENCY]
    config.setdefault(CONF_SAG_FREQUENCY, nominal - 1.5)
    config.setdefault(CONF_RECOVER_FREQUENCY, nominal - 0.5)
    if config[CONF_SAG_FREQUENCY] >= config[CONF_RECOVER_FREQUENCY]:
        raise cv.Invalid("sag_frequency must be below recover_frequency")
    if config[CONF_MIN_CURRENT] >= config[CONF_MAX_CURRENT]:
        raise cv.Invalid("min_current must be below max_current")
    names = [c[CONF_NAME] for c in config[CONF_CHARGERS]]
    if len(set(names)) != len(names):
        raise cv.Invalid("each charger needs its own name")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(GensetCharger),
            cv.GenerateID(CONF_SMARTGEN_ID): cv.use_id(SmartgenHSC941),
            cv.Optional(CONF_NOMINAL_FREQUENCY, default=60): cv.one_of(50, 60, int=True),
            # Below sag_frequency on two polls in a row the current is cut;
            # above recover_frequency for a minute it is raised again.
            # Defaults: nominal - 1.5 Hz and nominal - 0.5 Hz.
            cv.Optional(CONF_SAG_FREQUENCY): cv.float_range(min=40, max=65),
            cv.Optional(CONF_RECOVER_FREQUENCY): cv.float_range(min=40, max=65),
            # Limits of the current stepper, A per charger.
            cv.Optional(CONF_MIN_CURRENT, default=5): cv.float_range(min=0, max=1000),
            cv.Optional(CONF_MAX_CURRENT, default=100): cv.float_range(min=1, max=1000),
            # Wait between releasing one charger and the next.
            cv.Optional(
                CONF_STAGGER_TIME, default="45s"
            ): cv.positive_time_period_milliseconds,
            # Controller unreachable this long while charging on the generator: pause.
            cv.Optional(
                CONF_LINK_LOSS_TIMEOUT, default="30s"
            ): cv.positive_time_period_milliseconds,
            # In the order they are released onto the generator.
            cv.Required(CONF_CHARGERS): cv.All(
                cv.ensure_list(CHARGER_SCHEMA), cv.Length(min=1, max=MAX_CHARGERS)
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _validate,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    hub = await cg.get_variable(config[CONF_SMARTGEN_ID])
    cg.add(var.set_hub(hub))
    cg.add(var.set_sag_frequency(config[CONF_SAG_FREQUENCY]))
    cg.add(var.set_recover_frequency(config[CONF_RECOVER_FREQUENCY]))
    cg.add(var.set_current_range(config[CONF_MIN_CURRENT], config[CONF_MAX_CURRENT]))
    cg.add(var.set_stagger_time(config[CONF_STAGGER_TIME]))
    cg.add(var.set_link_loss_timeout(config[CONF_LINK_LOSS_TIMEOUT]))

    for conf in config[CONF_CHARGERS]:
        pause = await cg.get_variable(conf[CONF_PAUSE_SWITCH_ID])
        limit = await cg.get_variable(conf[CONF_CURRENT_LIMIT_ID])
        online = await cg.get_variable(conf[CONF_ONLINE_ID])
        # add_charger() opens a new slot; the set_last_*() calls below fill it.
        cg.add(var.add_charger(conf[CONF_NAME], pause, limit, online))
        for key, setter in (
            (CONF_AC_PRESENT_ID, "set_last_ac_present"),
            (CONF_STATE_ID, "set_last_state"),
            (CONF_HOLD_REASON_ID, "set_last_hold_reason"),
            (CONF_ERROR_ID, "set_last_error"),
            (CONF_OUTPUT_POWER_ID, "set_last_output_power"),
            (CONF_OUTPUT_CURRENT_ID, "set_last_output_current"),
            (CONF_BATTERY_VOLTAGE_ID, "set_last_battery_voltage"),
        ):
            if key in conf:
                entity = await cg.get_variable(conf[key])
                cg.add(getattr(var, setter)(entity))

    # Registered here, before any setup() runs: the hub's tasks read both once
    # they are going.
    cg.add(hub.register_bus_companion(var))
    cg.add(hub.set_load_controller(var))
