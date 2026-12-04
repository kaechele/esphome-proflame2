import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_CONFIG
from esphome.types import ConfigType

from .. import (
    PROFLAME2_CHILD_SCHEMA,
    Proflame2Child,
    Proflame2Function,
    proflame2_ns,
    register_proflame2_child,
)

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

CONF_AUX = "aux"
CONF_PILOT_LIGHT = "pilot_light"
CONF_SPLIT_FLOW = "split_flow"

ICON_CANDLE = "mdi:candle"
ICON_CALL_SPLIT = "mdi:call-split"
ICON_ELECTRIC_SWITCH = "mdi:electric-switch"

Proflame2Switch = proflame2_ns.class_(
    "Proflame2Switch", switch.Switch, cg.Component, Proflame2Child
)

_FUNCTIONS = {
    CONF_AUX: Proflame2Function.PROFLAME2_FUNCTION_AUX,
    CONF_PILOT_LIGHT: Proflame2Function.PROFLAME2_FUNCTION_PILOT_LIGHT,
    CONF_SPLIT_FLOW: Proflame2Function.PROFLAME2_FUNCTION_SPLIT_FLOW,
}

CONFIG_SCHEMA = PROFLAME2_CHILD_SCHEMA.extend(
    {
        cv.Optional(CONF_AUX): switch.switch_schema(
            Proflame2Switch,
            icon=ICON_ELECTRIC_SWITCH,
            default_restore_mode="DISABLED",
        ),
        cv.Optional(CONF_PILOT_LIGHT): switch.switch_schema(
            Proflame2Switch,
            icon=ICON_CANDLE,
            default_restore_mode="DISABLED",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_SPLIT_FLOW): switch.switch_schema(
            Proflame2Switch,
            icon=ICON_CALL_SPLIT,
            default_restore_mode="DISABLED",
        ),
    }
)


async def to_code(config: ConfigType) -> None:
    for key, function in _FUNCTIONS.items():
        if (conf := config.get(key)) is not None:
            var = await switch.new_switch(conf, function)
            await cg.register_component(var, conf)
            await register_proflame2_child(var, config)
