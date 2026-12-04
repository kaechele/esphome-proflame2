import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv
from esphome.const import CONF_DEFAULT_TRANSITION_LENGTH, CONF_GAMMA_CORRECT, CONF_LIGHT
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

Proflame2Light = proflame2_ns.class_(
    "Proflame2Light", light.LightOutput, cg.Component, Proflame2Child
)

CONF_FLAME = "flame"
ICON_FIREPLACE = "mdi:fireplace"

_FUNCTIONS = {
    CONF_LIGHT: Proflame2Function.PROFLAME2_FUNCTION_LIGHT,
    CONF_FLAME: Proflame2Function.PROFLAME2_FUNCTION_FLAME,
}

# Gamma correction and transitions make the 6 discrete levels behave non-linearly,
# so both are off by default.
_LEVEL_DEFAULTS = {
    cv.Optional(CONF_GAMMA_CORRECT, default=1.0): cv.positive_float,
    cv.Optional(
        CONF_DEFAULT_TRANSITION_LENGTH, default="0s"
    ): cv.positive_time_period_milliseconds,
}

CONFIG_SCHEMA = PROFLAME2_CHILD_SCHEMA.extend(
    {
        cv.Optional(CONF_LIGHT): light.light_schema(
            Proflame2Light, light.LightType.BRIGHTNESS_ONLY
        ).extend(_LEVEL_DEFAULTS),
        cv.Optional(CONF_FLAME): light.light_schema(
            Proflame2Light, light.LightType.BRIGHTNESS_ONLY, icon=ICON_FIREPLACE
        ).extend(_LEVEL_DEFAULTS),
    }
)


async def to_code(config: ConfigType) -> None:
    for key, function in _FUNCTIONS.items():
        if (conf := config.get(key)) is not None:
            var = await light.new_light(conf, function)
            await cg.register_component(var, conf)
            await register_proflame2_child(var, config)
