Import("env")
from pathlib import Path

version = Path(env["PROJECT_DIR"], "VERSION").read_text(encoding="utf-8").strip()
env.Append(CPPDEFINES=[("COREINK_SOLAR_VERSION", env.StringifyMacro(version))])
