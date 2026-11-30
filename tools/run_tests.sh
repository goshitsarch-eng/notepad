#!/usr/bin/env bash
# Runs the test suite headless. Usage: tools/run_tests.sh [--filter=text] [--file=name]
# The GODOT environment variable names the Godot 4.7 executable (default: godot).
set -euo pipefail
cd "$(dirname "$0")/.."
godot_bin="${GODOT:-godot}"
# The app is C++ (native/); the tests load its debug library from bin/.
if ! ls bin/libnotepad.*template_debug* > /dev/null 2>&1; then
  echo "bin/ has no debug build of the native library. Build it first: (cd native && scons)" >&2
  exit 1
fi
# The first run, or one after a class was added, needs the editor's import to register the
# script classes. It is quick when nothing changed.
"$godot_bin" --headless --path . --import > /dev/null 2>&1 || true
exec "$godot_bin" --headless --path . -s test/run_tests.gd -- "$@"
