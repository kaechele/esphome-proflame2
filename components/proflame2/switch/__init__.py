import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_CONFIG

from .. import CONF_PROFLAME2_ID, Proflame2, Proflame2_ns

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

CONF_AUX = "aux"
CONF_PILOT_LIGHT = "pilot_light"
CONF_SPLIT_FLOW = "split_flow"

ICON_CANDLE = "mdi:candle"
ICON_CALL_SPLIT = "mdi:call-split"
ICON_ELECTRIC_SWITCH = "mdi:electric-switch"

Proflame2AuxSwitch = Proflame2_ns.class_(
    "Proflame2AuxSwitch", cg.Component, cg.Parented.template(Proflame2), switch.Switch
)
Proflame2PilotLightSwitch = Proflame2_ns.class_(
    "Proflame2PilotLightSwitch",
    cg.Component,
    cg.Parented.template(Proflame2),
    switch.Switch,
)
Proflame2SplitFlowSwitch = Proflame2_ns.class_(
    "Proflame2SplitFlowSwitch",
    cg.Component,
    cg.Parented.template(Proflame2),
    switch.Switch,
)


CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PROFLAME2_ID): cv.use_id(Proflame2),
        cv.Optional(CONF_AUX): switch.switch_schema(
            Proflame2AuxSwitch,
            icon=ICON_ELECTRIC_SWITCH,
            default_restore_mode="DISABLED",
        ),
        cv.Optional(CONF_PILOT_LIGHT): switch.switch_schema(
            Proflame2PilotLightSwitch,
            icon=ICON_CANDLE,
            default_restore_mode="DISABLED",
            entity_category=ENTITY_CATEGORY_CONFIG,
        ),
        cv.Optional(CONF_SPLIT_FLOW): switch.switch_schema(
            Proflame2SplitFlowSwitch,
            icon=ICON_CALL_SPLIT,
            default_restore_mode="DISABLED",
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PROFLAME2_ID])

    for switch_type in [CONF_AUX, CONF_PILOT_LIGHT, CONF_SPLIT_FLOW]:
        if conf := config.get(switch_type):
            var = await switch.new_switch(conf)
            await cg.register_parented(var, parent)
            await cg.register_component(var, config)
