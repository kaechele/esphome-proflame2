import esphome.codegen as cg
from esphome.components import binary_sensor
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_PROFLAME2_ID, Proflame2

CODEOWNERS = ["@kaechele"]
DEPENDENCIES = ["proflame2"]

CONF_CONTROL_STATE = "control_state"

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_PROFLAME2_ID): cv.use_id(Proflame2),
        cv.Optional(CONF_CONTROL_STATE): binary_sensor.binary_sensor_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        ),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_PROFLAME2_ID])
    if control_config := config.get(CONF_CONTROL_STATE):
        control_sensor = await binary_sensor.new_binary_sensor(control_config)
        cg.add(parent.set_control_binary_sensor(control_sensor))
