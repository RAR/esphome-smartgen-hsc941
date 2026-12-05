#!/usr/bin/env bash
# Copy the sources EEZ Studio generated (eez/src/ui, after a Build) into the
# display component. ESPHome compiles the component as C++, hence the
# .c -> .cpp rename, and hence the one edit: "LV_PART_MAIN | LV_STATE_DEFAULT"
# ORs two different enums, which C++20 deprecates (a warning per line).
# LV_STATE_DEFAULT is 0, so dropping it changes nothing.
set -euo pipefail
cd "$(dirname "$0")"
dest=../components/smartgen_hsc941_display
for f in src/ui/*.h; do cp "$f" "$dest/"; done
for f in src/ui/*.c; do sed 's/ | LV_STATE_DEFAULT//' "$f" > "$dest/$(basename "${f%.c}").cpp"; done
echo "exported $(ls src/ui | wc -l) files to $dest"
