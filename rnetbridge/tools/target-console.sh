#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "${1:-}" == "--monitor" ]]; then
    # Espressif activation probes optional shell variables.
    set +u
    source /home/juergen/.espressif/tools/activate_idf_v6.1.1.sh
    set -u
    exec python -m esp_idf_monitor --no-reset \
        -p /dev/ttyACM0 -b 115200 --target esp32s3 \
        --toolchain-prefix xtensa-esp32s3-elf- \
        "$project_dir/build/rnetbridge.elf"
fi

if systemctl --user is-active --quiet rnetbridge-target-console.service; then
    exit 0
fi

# Use a dedicated profile so the target console keeps its 14-point font.
profile_id="bd3cf811-2d81-47bd-8cec-cf9263e9b471"
/usr/bin/python3 - "$profile_id" <<'PYTHON'
import ast
import subprocess
import sys

profile_id = sys.argv[1]
schema = "org.gnome.Terminal.ProfilesList"
raw = subprocess.check_output(["gsettings", "get", schema, "list"], text=True)
profiles = ast.literal_eval(raw.removeprefix("@as ").strip())
if profile_id not in profiles:
    profiles.append(profile_id)
    subprocess.run(["gsettings", "set", schema, "list", repr(profiles)], check=True)
PYTHON
profile_schema="org.gnome.Terminal.Legacy.Profile:/org/gnome/terminal/legacy/profiles:/:$profile_id/"
gsettings set "$profile_schema" visible-name 'rnetbridge Target'
gsettings set "$profile_schema" use-system-font false
gsettings set "$profile_schema" font 'Monospace 14'

exec systemd-run --user --unit=rnetbridge-target-console --collect \
    --property=Type=exec --working-directory="$project_dir" \
    gnome-terminal --window --wait --profile="$profile_id" \
    --title='rnetbridge – Target-Konsole USB' \
    --working-directory="$project_dir" \
    -- /bin/bash "$project_dir/tools/target-console.sh" --monitor
