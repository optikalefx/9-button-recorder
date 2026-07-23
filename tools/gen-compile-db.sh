#!/usr/bin/env bash
# Regenerate the clangd compilation database for a sketch so the editor
# (Zed / clangd) understands the ESP32 core + library include paths and defines.
#
# Arduino builds work without this — it exists purely to feed the language
# server. Re-run it after adding/removing libraries or #include lines that pull
# in new libraries. Usage: tools/gen-compile-db.sh [SketchDir]  (default: SoundBoard)
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH="${1:-SoundBoard}"
FQBN="esp32:esp32:esp32s3"
BUILD_PATH="$REPO_ROOT/$SKETCH/build"
CDB="$BUILD_PATH/compile_commands.json"

cd "$REPO_ROOT"

# --only-compilation-database emits compile_commands.json without a full build.
arduino-cli compile \
  --fqbn "$FQBN" \
  --build-property build.extra_flags=-DARDUINO_USB_CDC_ON_BOOT=1 \
  --only-compilation-database \
  --build-path "$BUILD_PATH" \
  "$SKETCH" || true   # library-detection warnings are non-fatal; the DB still lands

[ -f "$CDB" ] || { echo "error: $CDB was not generated" >&2; exit 1; }

# Arduino compiles a generated build/sketch/<name>.ino.cpp, so clangd has no
# command for the real .ino and reports "expected exactly one compiler job".
# Clone that entry onto the real .ino as an explicit C++ translation unit.
python3 - "$CDB" "$REPO_ROOT/$SKETCH" <<'PY'
import json, os, sys
cdb_path, sketch_dir = sys.argv[1], sys.argv[2]
name = os.path.basename(sketch_dir)
real_ino = os.path.join(sketch_dir, name + ".ino")

db = json.load(open(cdb_path))
db = [e for e in db if e["file"] != real_ino]          # drop stale injected entry

src = next((e for e in db if e["file"].endswith(name + ".ino.cpp")), None)
if src:
    args = [a for a in src["arguments"] if not a.endswith(".ino.cpp")]
    if "-x" not in args:
        args += ["-x", "c++"]
    # Arduino prepends #include <Arduino.h> to every sketch before compiling;
    # force-include it so Serial/delay/etc. resolve in the raw .ino.
    if "Arduino.h" not in args:
        args += ["-include", "Arduino.h"]
    db.append({"directory": src["directory"], "arguments": args + [real_ino],
               "file": real_ino})
    json.dump(db, open(cdb_path, "w"), indent=1)
    print(f"injected .ino entry -> {real_ino}")
else:
    print("warning: no .ino.cpp entry found; skipped .ino injection")
PY

echo "compilation database ready: $CDB"
