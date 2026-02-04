import esphome.codegen as cg
from esphome.components import fan
import esphome.config_validation as cv

from .. import CONF_PROFLAME2_ID, Proflame2, Proflame2_ns

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

Proflame2Fan = Proflame2_ns.class_(
    "Proflame2Fan", cg.Component, cg.Parented.template(Proflame2), fan.Fan
)

CONFIG_SCHEMA = fan.fan_schema(Proflame2Fan).extend(
    {
        cv.GenerateID(CONF_PROFLAME2_ID): cv.use_id(Proflame2),
    }
)


CONF_FAN = "fan"


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PROFLAME2_ID])

    var = await fan.new_fan(config)
    await cg.register_parented(var, parent)
    await cg.register_component(var, config)
