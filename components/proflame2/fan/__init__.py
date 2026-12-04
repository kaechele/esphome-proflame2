import esphome.codegen as cg
from esphome.components import fan
from esphome.types import ConfigType

from .. import (
    PROFLAME2_CHILD_SCHEMA,
    Proflame2Child,
    proflame2_ns,
    register_proflame2_child,
)

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

Proflame2Fan = proflame2_ns.class_(
    "Proflame2Fan", cg.Component, fan.Fan, Proflame2Child
)

CONFIG_SCHEMA = fan.fan_schema(Proflame2Fan).extend(PROFLAME2_CHILD_SCHEMA)


async def to_code(config: ConfigType) -> None:
    var = await fan.new_fan(config)
    await cg.register_component(var, config)
    await register_proflame2_child(var, config)
