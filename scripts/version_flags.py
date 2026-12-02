Import("env")
import datetime
import os
from pathlib import Path

version = Path(env["PROJECT_DIR"], "VERSION").read_text(encoding="utf-8").strip()
epoch = os.environ.get("SOURCE_DATE_EPOCH")
if epoch:
    build_date = datetime.datetime.fromtimestamp(
        int(epoch), tz=datetime.timezone.utc
    ).strftime("%Y-%m-%d")
else:
    build_date = datetime.date.today().isoformat()

env.Append(
    CPPDEFINES=[
        ("COREINK_SOLAR_VERSION", env.StringifyMacro(version)),
        ("COREINK_BUILD_DATE", env.StringifyMacro(build_date)),
    ]
)
