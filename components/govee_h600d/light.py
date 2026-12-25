"""Light for the Govee H600D: same colours and LED bus frames as firmware 1.00.14.

Drives the BP5758D-type LED chip itself. ESPHome's own bp5758d driver leaves out the
stop condition whenever the last data bit is 1; Govee always sends one.
"""
from esphome import pins
import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv
from esphome.const import CONF_CLOCK_PIN, CONF_DATA_PIN, CONF_GAMMA_CORRECT, CONF_OUTPUT_ID

CONF_CIE_CURVE = "cie_curve"
CONF_EXTEND_LOW_RANGE = "extend_low_range"

ns = cg.esphome_ns.namespace("govee_h600d")
GoveeH600D = ns.class_("GoveeH600D", light.LightOutput, cg.Component)

CONFIG_SCHEMA = light.RGB_LIGHT_SCHEMA.extend(
    {
        cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(GoveeH600D),
        cv.Required(CONF_DATA_PIN): pins.gpio_output_pin_schema,
        cv.Required(CONF_CLOCK_PIN): pins.gpio_output_pin_schema,
        # The defaults dim like Govee: linear, down to 1 % for whites and 5 % for colours.
        cv.Optional(CONF_GAMMA_CORRECT, default=1.0): cv.positive_float,
        # true: CIE 1931 dimming instead of gamma_correct
        cv.Optional(CONF_CIE_CURVE, default=False): cv.boolean,
        # true: 1 % is the lowest step of the LED driver, false: the lowest brightness Govee uses
        cv.Optional(CONF_EXTEND_LOW_RANGE, default=False): cv.boolean,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await cg.register_component(var, config)
    await light.register_light(var, config)
    cg.add(var.set_data_pin(await cg.gpio_pin_expression(config[CONF_DATA_PIN])))
    cg.add(var.set_clock_pin(await cg.gpio_pin_expression(config[CONF_CLOCK_PIN])))
    cg.add(var.set_cie_curve(config[CONF_CIE_CURVE]))
    cg.add(var.set_extend_low_range(config[CONF_EXTEND_LOW_RANGE]))
    cg.add(var.set_gamma(config[CONF_GAMMA_CORRECT]))
