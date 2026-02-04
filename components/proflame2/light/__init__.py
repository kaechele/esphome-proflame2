import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv
from esphome.const import CONF_DEFAULT_TRANSITION_LENGTH, CONF_GAMMA_CORRECT, CONF_LIGHT

from .. import CONF_PROFLAME2_ID, Proflame2, Proflame2_ns

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

Proflame2Light = Proflame2_ns.class_(
    "Proflame2Light", cg.Component, cg.Parented.template(Proflame2), light.LightOutput
)
Proflame2Flame = Proflame2_ns.class_(
    "Proflame2Flame", cg.Component, cg.Parented.template(Proflame2), light.LightOutput
)

CONF_FLAME = "flame"
ICON_FIREPLACE = "mdi:fireplace"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PROFLAME2_ID): cv.use_id(Proflame2),
        cv.Optional(CONF_LIGHT): light.light_schema(
            Proflame2Light, light.LightType.BRIGHTNESS_ONLY
        ).extend(
            # Gamma correction and transitions cause the lights to behave non-linearly
            # given we have only 6 discrete steps of brightness to work with.
            # So we disable gamma correction and transitions by default for both the
            # light and the flame.
            {
                cv.Optional(CONF_GAMMA_CORRECT, default=1.0): cv.positive_float,
                cv.Optional(
                    CONF_DEFAULT_TRANSITION_LENGTH, default="0s"
                ): cv.positive_time_period_milliseconds,
            }
        ),
        cv.Optional(CONF_FLAME): light.light_schema(
            Proflame2Flame, light.LightType.BRIGHTNESS_ONLY, icon=ICON_FIREPLACE
        ).extend(
            {
                cv.Optional(CONF_GAMMA_CORRECT, default=1.0): cv.positive_float,
                cv.Optional(
                    CONF_DEFAULT_TRANSITION_LENGTH, default="0s"
                ): cv.positive_time_period_milliseconds,
            }
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PROFLAME2_ID])

    for light_type in [CONF_LIGHT, CONF_FLAME]:
        if conf := config.get(light_type):
            var = await light.new_light(conf)
            await cg.register_parented(var, parent)
            await cg.register_component(var, config)
