#!/usr/bin/env bash
# Drives the app's window without a display: kde/tests/ui.sh <folder with user1.dat and user2.dat> [<screenshot folder>]
# Works on a copy, with its own settings and backups, so the real saves are only read. Needs a finished kde/build.sh.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
shots="${2:-$work/shots}"
mkdir -p "$work"/{saves/1,state,config,data} "$shots"
cp "$1"/user1.dat "$1"/user2.dat "$work/saves/1/"

env SILKEDIT_SAVES="$work/saves" SILKEDIT_STATE="$work/state" \
  XDG_CONFIG_HOME="$work/config" XDG_STATE_HOME="$work/state" \
  QT_QPA_PLATFORM=offscreen QT_QPA_PLATFORMTHEME=kde QT_QUICK_BACKEND=software LANGUAGE=en_US \
  timeout 60 "$here/../build/bin/ui-test" "$shots"
