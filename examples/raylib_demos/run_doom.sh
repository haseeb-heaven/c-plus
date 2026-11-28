#!/bin/sh
# Backwards-compatible entry point.
# Canonical runner with PLAY/PROOF docs: examples/doom3d/run.sh
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec sh "$D/../doom3d/run.sh" "$@"
