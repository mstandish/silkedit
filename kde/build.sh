#!/usr/bin/env bash
# Compiles the KDE app in a container with rootless podman.
#   kde/build.sh            build it. The binary ends up in kde/build/bin/silkedit-kde
#   kde/build.sh install    build it, then install it for the current user in ~/.local
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="$(dirname "$here")"
fedora="${SILKEDIT_FEDORA:-$(. /etc/os-release && [ "$ID" = fedora ] && echo "$VERSION_ID" || echo 44)}"
image="localhost/silkedit-kde-build:$fedora"

in_container() {
  # label=disable: don't relabel the checkout for SELinux
  podman run --rm --network none --userns=keep-id --security-opt label=disable \
    -v "$repo":"$repo" -w "$here" "$image" "$@"
}

podman build --build-arg FEDORA="$fedora" -t "$image" -f "$here/Containerfile" "$here/tools"
in_container cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
in_container cmake --build build --target all engine-cli ui-test
echo "Built $here/build/bin/silkedit-kde"

if [ "${1:-}" = install ]; then
  rm -rf "$here/build/stage"
  in_container env DESTDIR="$here/build/stage" cmake --install build --strip
  mkdir -p "$HOME/.local"
  cp -rT "$here/build/stage$HOME/.local" "$HOME/.local"
  # Let the application menu pick up the new entry
  if command -v kbuildsycoca6 >/dev/null; then kbuildsycoca6 >/dev/null 2>&1 || true; fi
  echo "Installed $HOME/.local/bin/silkedit-kde"
fi
