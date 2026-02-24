import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv

from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]

mbus_ns = cg.esphome_ns.namespace("mbus")
Mbus = mbus_ns.class_("Mbus", cg.PollingComponent, uart.UARTDevice)
MULTI_CONF = True

CONF_PRIMARY_ADDRESS = "primary_address"
CONF_SECONDARY_ADDRESS = "secondary_address"
CONF_BUS = "bus"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Mbus),
            cv.Optional(CONF_PRIMARY_ADDRESS, default=0xFE): cv.int_range(0x00, 0xFF),
            cv.Optional(CONF_SECONDARY_ADDRESS, default=0xffffffffffffffff): cv.int_range(0x0000000000000000, 0xffffffffffffffff),
            cv.Optional(CONF_BUS, default=True): cv.boolean,
        }
    )
    .extend(cv.polling_component_schema("60s"))
    .extend(uart.UART_DEVICE_SCHEMA)
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    await uart.register_uart_device(var, config)

    cg.add(var.set_bus(config[CONF_BUS]))
    cg.add(var.set_primary_address(config[CONF_PRIMARY_ADDRESS]))
    cg.add(var.set_secondary_address(config[CONF_SECONDARY_ADDRESS]))
    
