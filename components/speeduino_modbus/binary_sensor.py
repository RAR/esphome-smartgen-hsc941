import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import (
    DEVICE_CLASS_CONNECTIVITY,
    DEVICE_CLASS_PROBLEM,
    DEVICE_CLASS_RUNNING,
    ENTITY_CATEGORY_DIAGNOSTIC,
)

from . import CONF_SPEEDUINO_MODBUS_ID, FlagId, SpeeduinoModbus

DEPENDENCIES = ["speeduino_modbus"]

# The module answers on the bus and its register map is a known one. Separate
# from the HSC941's link state.
CONF_CONNECTED = "connected"

_plain = binary_sensor.binary_sensor_schema
_problem = lambda: binary_sensor.binary_sensor_schema(device_class=DEVICE_CLASS_PROBLEM)  # noqa: E731

# config key -> (FlagId enumerator, schema)
FLAGS = {
    # Status bits
    "running": ("FLAG_RUNNING", _plain(device_class=DEVICE_CLASS_RUNNING)),
    "cranking": ("FLAG_CRANKING", _plain()),
    "full_sync": ("FLAG_FULL_SYNC", _plain()),
    "half_sync": ("FLAG_HALF_SYNC", _plain()),
    "protection_active": ("FLAG_PROTECTION_ACTIVE", _problem()),
    "soft_limiter": ("FLAG_SOFT_LIMITER", _plain()),
    "second_spark_table": ("FLAG_SECOND_SPARK_TABLE", _plain()),
    "hardware_test_mode": ("FLAG_HARDWARE_TEST_MODE", _plain()),
    # Which engine protection is active
    "rpm_limit_protection": ("FLAG_RPM_LIMIT_PROTECTION", _problem()),
    "boost_protection": ("FLAG_BOOST_PROTECTION", _problem()),
    "oil_protection": ("FLAG_OIL_PROTECTION", _problem()),
    "afr_protection": ("FLAG_AFR_PROTECTION", _problem()),
    "coolant_protection": ("FLAG_COOLANT_PROTECTION", _problem()),
    "io_error": ("FLAG_IO_ERROR", _problem()),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_SPEEDUINO_MODBUS_ID): cv.use_id(SpeeduinoModbus),
        cv.Optional(CONF_CONNECTED): _plain(
            device_class=DEVICE_CLASS_CONNECTIVITY,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        **{cv.Optional(key): schema for key, (_, schema) in FLAGS.items()},
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_SPEEDUINO_MODBUS_ID])
    if CONF_CONNECTED in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_CONNECTED])
        cg.add(parent.set_connected_binary_sensor(sens))
    for key, (enumerator, _) in FLAGS.items():
        if key in config:
            sens = await binary_sensor.new_binary_sensor(config[key])
            cg.add(parent.set_flag(getattr(FlagId, enumerator), sens))
