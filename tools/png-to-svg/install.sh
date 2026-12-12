#!/usr/bin/env bash
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
python=${PYTHON:-python3}
"$python" -m venv "$here/.venv"
"$here/.venv/bin/python" -m pip install -r "$here/requirements.txt"
"$here/.venv/bin/python" -c 'import vtracer, PIL; print("VTracer", vtracer.__version__, "Pillow", PIL.__version__)'
echo "Bereit: $here/png-to-svg --help"
