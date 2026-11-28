"""CMake compiler launcher used by VM library incremental-build tests."""
import json
import os
import subprocess
import sys

with open(os.environ["WIO_TEST_CXX_TRACE"], "a", encoding="utf-8") as trace:
    trace.write(json.dumps(sys.argv[1:]) + "\n")
sys.exit(subprocess.call(sys.argv[1:]))
