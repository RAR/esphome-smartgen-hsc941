import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.const import (
    CONF_ID,
    CONF_ADDRESS,
    CONF_BAUD_RATE,
    CONF_PORT,
    CONF_PROTOCOL,
    CONF_UPDATE_INTERVAL,
    CONF_RX_PIN,
    CONF_TX_PIN,
)

CODEOWNERS = ["@rar"]
DEPENDENCIES = []
AUTO_LOAD = ["sensor", "binary_sensor", "button"]
MULTI_CONF = True

CONF_FLOW_CONTROL_PIN = "flow_control_pin"
CONF_RS485_HW_MODE = "rs485_hw_mode"
CONF_UART_NUM = "uart_num"
CONF_HOST = "host"

smartgen_hsc941_ns = cg.esphome_ns.namespace("smartgen_hsc941")
SmartgenHSC941 = smartgen_hsc941_ns.class_("SmartgenHSC941", cg.PollingComponent)

Transport = smartgen_hsc941_ns.enum("Transport")
# TCP framing, selected with `protocol:` when `host:` is set.
#   tcp          - Modbus TCP (MBAP header, no CRC): standard gateways/proxies, port 502
#   rtu_over_tcp - raw RTU frames with CRC: transparent serial-to-TCP bridges
TCP_PROTOCOLS = {
    "tcp": Transport.TRANSPORT_TCP,
    "rtu_over_tcp": Transport.TRANSPORT_RTU_OVER_TCP,
}

UART_ONLY_OPTIONS = (
    CONF_TX_PIN,
    CONF_RX_PIN,
    CONF_FLOW_CONTROL_PIN,
    CONF_RS485_HW_MODE,
    CONF_UART_NUM,
    CONF_BAUD_RATE,
)
TCP_ONLY_OPTIONS = (CONF_PORT, CONF_PROTOCOL)


def _validate_transport(config):
    """Either a local RS485 UART (tx_pin + rx_pin) or a TCP gateway (host)."""
    if CONF_HOST in config:
        for key in UART_ONLY_OPTIONS:
            if key in config:
                raise cv.Invalid(
                    f"'{key}' is a UART option and cannot be used together with 'host'",
                    path=[key],
                )
        return config

    for key in TCP_ONLY_OPTIONS:
        if key in config:
            raise cv.Invalid(f"'{key}' requires 'host'", path=[key])
    for key in (CONF_TX_PIN, CONF_RX_PIN):
        if key not in config:
            raise cv.Invalid(
                f"'{key}' is required for a UART connection "
                "(or set 'host' to connect through a Modbus TCP gateway)"
            )
    return config

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(SmartgenHSC941),
            cv.Optional(CONF_ADDRESS, default=1): cv.int_range(min=1, max=247),
            # --- Local RS485 UART ---
            cv.Optional(CONF_BAUD_RATE): cv.int_range(min=1200, max=115200),
            cv.Optional(CONF_TX_PIN): pins.internal_gpio_output_pin_number,
            cv.Optional(CONF_RX_PIN): pins.internal_gpio_input_pin_number,
            cv.Optional(CONF_FLOW_CONTROL_PIN): pins.internal_gpio_output_pin_number,
            cv.Optional(CONF_RS485_HW_MODE): cv.boolean,
            cv.Optional(CONF_UART_NUM): cv.int_range(min=0, max=2),
            # --- Modbus TCP gateway / proxy ---
            cv.Optional(CONF_HOST): cv.All(
                cv.requires_component("network"), cv.domain
            ),
            cv.Optional(CONF_PORT): cv.port,
            cv.Optional(CONF_PROTOCOL): cv.enum(TCP_PROTOCOLS, lower=True),
            cv.Optional(CONF_UPDATE_INTERVAL, default="5s"): cv.update_interval,
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _validate_transport,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    cg.add(var.set_address(config[CONF_ADDRESS]))

    if CONF_HOST in config:
        cg.add(var.set_transport(config.get(CONF_PROTOCOL, TCP_PROTOCOLS["tcp"])))
        cg.add(var.set_host(str(config[CONF_HOST])))
        cg.add(var.set_port(config.get(CONF_PORT, 502)))
        return

    cg.add(var.set_baud_rate(config.get(CONF_BAUD_RATE, 9600)))
    cg.add(var.set_tx_pin(config[CONF_TX_PIN]))
    cg.add(var.set_rx_pin(config[CONF_RX_PIN]))
    cg.add(var.set_uart_num(config.get(CONF_UART_NUM, 1)))
    if CONF_FLOW_CONTROL_PIN in config:
        cg.add(var.set_flow_control_pin(config[CONF_FLOW_CONTROL_PIN]))
    cg.add(var.set_rs485_hw_mode(config.get(CONF_RS485_HW_MODE, False)))
