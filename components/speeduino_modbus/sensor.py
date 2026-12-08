import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    DEVICE_CLASS_ATMOSPHERIC_PRESSURE,
    DEVICE_CLASS_DURATION,
    DEVICE_CLASS_PRESSURE,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_DEGREES,
    UNIT_MILLISECOND,
    UNIT_SECOND,
    UNIT_VOLT,
)

from . import CONF_SPEEDUINO_MODBUS_ID, SensorId, SpeeduinoModbus

DEPENDENCIES = ["speeduino_modbus"]

UNIT_KPA = "kPa"
UNIT_RPM = "RPM"
UNIT_BYTES = "B"

CONF_MAP_VERSION = "map_version"


def _schema(unit, icon, accuracy, device_class=None, state_class=STATE_CLASS_MEASUREMENT, diagnostic=False):
    kwargs = {
        "unit_of_measurement": unit,
        "icon": icon,
        "accuracy_decimals": accuracy,
        "state_class": state_class,
    }
    if device_class is not None:
        kwargs["device_class"] = device_class
    if diagnostic:
        kwargs["entity_category"] = ENTITY_CATEGORY_DIAGNOSTIC
    return sensor.sensor_schema(**kwargs)


# config key -> (SensorId enumerator, schema)
SENSORS = {
    "rpm": ("SENSOR_RPM", _schema(UNIT_RPM, "mdi:engine", 0)),
    "map": ("SENSOR_MAP", _schema(UNIT_KPA, "mdi:gauge", 0, DEVICE_CLASS_PRESSURE)),
    "barometer": (
        "SENSOR_BAROMETER",
        _schema(UNIT_KPA, "mdi:gauge", 0, DEVICE_CLASS_ATMOSPHERIC_PRESSURE),
    ),
    "coolant_temperature": (
        "SENSOR_COOLANT_TEMPERATURE",
        _schema(UNIT_CELSIUS, "mdi:thermometer", 0, DEVICE_CLASS_TEMPERATURE),
    ),
    # The intake-air register: on this module it is the board's own thermistor.
    "module_temperature": (
        "SENSOR_MODULE_TEMPERATURE",
        _schema(UNIT_CELSIUS, "mdi:thermometer", 0, DEVICE_CLASS_TEMPERATURE),
    ),
    "battery_voltage": (
        "SENSOR_BATTERY_VOLTAGE",
        _schema(UNIT_VOLT, "mdi:car-battery", 1, DEVICE_CLASS_VOLTAGE),
    ),
    "ignition_advance": (
        "SENSOR_IGNITION_ADVANCE",
        _schema(UNIT_DEGREES, "mdi:angle-acute", 0),
    ),
    "dwell": ("SENSOR_DWELL", _schema(UNIT_MILLISECOND, "mdi:timer-outline", 2)),
    "sync_loss_count": (
        "SENSOR_SYNC_LOSS_COUNT",
        _schema("", "mdi:sync-alert", 0, state_class=STATE_CLASS_TOTAL_INCREASING),
    ),
    "uptime": (
        "SENSOR_UPTIME",
        _schema(
            UNIT_SECOND,
            "mdi:timer",
            0,
            DEVICE_CLASS_DURATION,
            STATE_CLASS_TOTAL_INCREASING,
            diagnostic=True,
        ),
    ),
    # Seconds since the engine started; back to 0 when it stops.
    "engine_run_time": (
        "SENSOR_ENGINE_RUN_TIME",
        _schema(UNIT_SECOND, "mdi:timer", 0, DEVICE_CLASS_DURATION),
    ),
    "loops_per_second": (
        "SENSOR_LOOPS_PER_SECOND",
        _schema("", "mdi:speedometer", 0, diagnostic=True),
    ),
    "free_ram": ("SENSOR_FREE_RAM", _schema(UNIT_BYTES, "mdi:memory", 0, diagnostic=True)),
    # The module's own Modbus counters; each wraps at 65535.
    "bus_frames": ("SENSOR_BUS_FRAMES", _schema("", "mdi:counter", 0, diagnostic=True)),
    "bus_replies": ("SENSOR_BUS_REPLIES", _schema("", "mdi:counter", 0, diagnostic=True)),
    "bus_exceptions": (
        "SENSOR_BUS_EXCEPTIONS",
        _schema("", "mdi:counter", 0, diagnostic=True),
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_SPEEDUINO_MODBUS_ID): cv.use_id(SpeeduinoModbus),
        **{cv.Optional(key): schema for key, (_, schema) in SENSORS.items()},
        cv.Optional(CONF_MAP_VERSION): _schema("", "mdi:numeric", 0, diagnostic=True),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_SPEEDUINO_MODBUS_ID])
    for key, (enumerator, _) in SENSORS.items():
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(parent.set_sensor(getattr(SensorId, enumerator), sens))
    if CONF_MAP_VERSION in config:
        sens = await sensor.new_sensor(config[CONF_MAP_VERSION])
        cg.add(parent.set_map_version_sensor(sens))
