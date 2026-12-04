import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv
from esphome.cpp_generator import MockObj
from esphome.types import ConfigType

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["uart"]
DOMAIN = "proflame2"

proflame2_ns = cg.esphome_ns.namespace("proflame2")

Proflame2 = proflame2_ns.class_("Proflame2", cg.PollingComponent, uart.UARTDevice)
Proflame2Child = proflame2_ns.class_("Proflame2Child", cg.Parented.template(Proflame2))
Proflame2Function = proflame2_ns.enum("Proflame2Function", is_class=True)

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
    DOMAIN,
    require_tx=True,
    require_rx=True,
    baud_rate=9600,
    parity="NONE",
    stop_bits=1,
)

PROFLAME2_CHILD_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PROFLAME2_ID): cv.use_id(Proflame2),
    }
)

_register_child = cg.slot_list("PROFLAME2_CHILD_COUNT", "register_child", DOMAIN)


async def register_proflame2_child(var: MockObj, config: ConfigType) -> None:
    """Attach an entity to its hub, which tells it when its function changes."""
    parent = await cg.get_variable(config[CONF_PROFLAME2_ID])
    await cg.register_parented(var, parent)
    cg.add(_register_child(parent, var))


async def to_code(config: ConfigType) -> None:
    await uart.new_uart_component(config)
