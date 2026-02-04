import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv
from esphome.const import CONF_ID

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["uart"]

Proflame2_ns = cg.esphome_ns.namespace("proflame2")

Proflame2 = Proflame2_ns.class_("Proflame2", cg.PollingComponent, uart.UARTDevice)

CONF_PROFLAME2_ID = "proflame2_id"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Proflame2),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.polling_component_schema("1s"))
)


FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "proflame2",
    require_tx=True,
    require_rx=True,
    baud_rate=9600,
    parity="NONE",
    stop_bits=1,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
