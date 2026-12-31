"""Kanti TTS: a small English voice that speaks offline on an ESP32-S3."""

from pathlib import Path

from esphome import automation
import esphome.codegen as cg
from esphome.components import esp32, speaker
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_SPEAKER, CONF_TEXT

CODEOWNERS = ["@kantiai"]
DEPENDENCIES = ["esp32", "psram", "speaker"]
CONF_ON_FINISHED = "on_finished"

kanti_ns = cg.esphome_ns.namespace("kanti_tts")
KantiTTS = kanti_ns.class_("KantiTTS", cg.Component)
SpeakAction = kanti_ns.class_("SpeakAction", automation.Action)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(KantiTTS),
            cv.Required(CONF_SPEAKER): cv.use_id(speaker.Speaker),
            cv.Optional(CONF_ON_FINISHED): automation.validate_automation(single=True),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    esp32.only_on_variant(supported=[esp32.const.VARIANT_ESP32S3]),
)


async def to_code(config):
    esp32.add_idf_component(
        name="kanti", path=str(Path(__file__).resolve().parent / "kanti")
    )
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_speaker(await cg.get_variable(config[CONF_SPEAKER])))
    if CONF_ON_FINISHED in config:
        await automation.build_automation(
            var.get_finished_trigger(), [], config[CONF_ON_FINISHED]
        )


@automation.register_action(
    "kanti_tts.speak",
    SpeakAction,
    cv.maybe_simple_value(
        {
            cv.GenerateID(): cv.use_id(KantiTTS),
            cv.Required(CONF_TEXT): cv.templatable(cv.string_strict),
        },
        key=CONF_TEXT,
    ),
    synchronous=True,
)
async def speak_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    var = cg.new_Pvariable(action_id, template_arg, parent)
    cg.add(var.set_text(await cg.templatable(config[CONF_TEXT], args, cg.std_string)))
    return var
