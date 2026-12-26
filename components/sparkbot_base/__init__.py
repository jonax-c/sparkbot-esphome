"""SparkBot board-specific firmware helpers loaded by the ESPHome package."""
import esphome.config_validation as cv

CONFIG_SCHEMA = cv.Schema({})
DEPENDENCIES = ["esp32"]

async def to_code(config):
    pass
