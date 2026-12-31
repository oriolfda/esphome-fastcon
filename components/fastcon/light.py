"""Light platform for Fastcon BLE lights."""

import esphome.codegen as cg
import esphome.final_validate as fv
import esphome.config_validation as cv
from esphome.components import light
from esphome.const import CONF_ID, CONF_LIGHT_ID, CONF_OUTPUT_ID
from .fastcon_controller import FastconController

# New config key to toggle RGBCW capability per-entity
CONF_SUPPORTS_CWWW = "supports_cwww"

DEPENDENCIES = ["esp32_ble"]
AUTO_LOAD = ["light"]

CONF_CONTROLLER_ID = "controller_id"
CONF_GROUP_ID = "group_id"  # New configuration key for groups

fastcon_ns = cg.esphome_ns.namespace("fastcon")
FastconLight = fastcon_ns.class_("FastconLight", light.LightOutput, cg.Component)

def validate_members(config):
    if CONF_GROUP_ID in config and CONF_LIGHT_ID in config:
        raise cv.Invalid("Specify either light_id or group_id")
    members = [str(m) for m in config.get("members", [])]
    if members and CONF_GROUP_ID not in config:
        raise cv.Invalid("Only groups can have members")
    if len(set(members)) != len(members) or str(config[CONF_OUTPUT_ID]) in members:
        raise cv.Invalid("Duplicate member or self-reference")
    return config


CONFIG_SCHEMA = cv.All(
    light.BRIGHTNESS_ONLY_LIGHT_SCHEMA
    .extend(
        {
            cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(FastconLight),
            # Changed from Required to Optional for light_id
            cv.Optional(CONF_LIGHT_ID): cv.int_range(min=1, max=255),
            # New optional group_id parameter
            cv.Optional(CONF_GROUP_ID): cv.int_range(min=1, max=255),
            cv.Optional(CONF_CONTROLLER_ID, default="fastcon_controller"): cv.use_id(FastconController),
            cv.Optional("members"): cv.ensure_list(cv.use_id(FastconLight)),
            cv.Optional(CONF_SUPPORTS_CWWW, default=False): cv.boolean,
        }
    )
    .extend(cv.COMPONENT_SCHEMA),
    # VALIDATION: Must have either light_id OR group_id
    cv.has_at_least_one_key(CONF_LIGHT_ID, CONF_GROUP_ID), validate_members
)

async def to_code(config):
    # FIX: Create without initial light_id parameter    
    light_id_value = config.get(CONF_LIGHT_ID, 0)
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID], light_id_value)
    cg.add(var.set_display_key(str(config[CONF_OUTPUT_ID]).removesuffix("_out")))
    #var = cg.new_Pvariable(config[CONF_OUTPUT_ID], config[CONF_LIGHT_ID])

    await cg.register_component(var, config)
    await light.register_light(var, config)

    # Assign the appropriate ID (light_id or group_id)
    if CONF_LIGHT_ID in config:
        light_id = config[CONF_LIGHT_ID]
        cg.add(var.set_light_id(light_id))
    elif CONF_GROUP_ID in config:
        group_id = config[CONF_GROUP_ID]
        # This calls the new set_group_id() method in C++
        cg.add(var.set_group_id(group_id))


    controller = await cg.get_variable(config[CONF_CONTROLLER_ID])
    cg.add(var.set_controller(controller))
    state = await cg.get_variable(config[CONF_ID])
    cg.add(var.bind_state(state))
    for member_id in config.get("members", []):
        member = await cg.get_variable(member_id)
        cg.add(controller.groups.add(var, member))

    if config.get(CONF_SUPPORTS_CWWW):
        cg.add(var.set_supports_cwww(True))

def validate_topology(config):
    full = fv.full_config.get()
    for member in config.get("members", []):
        target = full.get_config_for_path(full.get_path_for_id(member)[:-1])
        if CONF_LIGHT_ID not in target:
            raise cv.Invalid("Group members must be individual FastCon outputs")
        if str(target[CONF_CONTROLLER_ID]) != str(config[CONF_CONTROLLER_ID]):
            raise cv.Invalid("Group and members must share a FastCon controller")
    return config


FINAL_VALIDATE_SCHEMA = validate_topology
