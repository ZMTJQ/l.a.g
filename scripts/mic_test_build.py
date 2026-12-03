Import("env")

import os

env.BuildSources(
    os.path.join("$BUILD_DIR", "mic_test"),
    os.path.join("$PROJECT_DIR", "test")
)