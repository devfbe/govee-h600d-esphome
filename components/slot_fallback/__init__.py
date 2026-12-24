"""Crash loop -> boot the other app slot again (after the first install: Govee's own firmware).

ESPHome's safe mode never does this while OTA is possible, and it starts Wi-Fi as well,
so a crash inside the Wi-Fi start would loop forever.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome.core import CoroPriority, coroutine_with_priority

DEPENDENCIES = ["esp32"]
SlotFallback = cg.esphome_ns.namespace("slot_fallback").class_("SlotFallback", cg.Component)
CONFIG_SCHEMA = cv.Schema({cv.GenerateID(): cv.declare_id(SlotFallback)}).extend(cv.COMPONENT_SCHEMA)


# Before safe_mode (APPLICATION), which returns from setup() when it becomes active.
@coroutine_with_priority(CoroPriority.CORE)
async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.check())
