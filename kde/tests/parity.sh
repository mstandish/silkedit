#!/usr/bin/env bash
# Checks the app's engine against the Ruby engine: kde/tests/parity.sh <save.dat>
# The save is only read. Needs a finished kde/build.sh and the localhost/silkedit image (see container/Containerfile),
# which provides Ruby and the gems. The Ruby code itself comes from this checkout.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="$(dirname "$(dirname "$here")")"
save="$(realpath "$1")"

podman run --rm --network none --security-opt label=disable --entrypoint ruby \
  -v "$repo":/repo:ro -v "$save":/save.dat:ro \
  "${SILKEDIT_IMAGE:-localhost/silkedit:latest}" /repo/kde/tests/parity.rb /save.dat \
  | python3 "$here/parity.py" "$here/../build/bin/engine-cli" "$save"
