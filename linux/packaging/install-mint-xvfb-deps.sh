#!/bin/sh
set -eu

SCRIPT_PATH=$(readlink -f "$0")

if [ "$(id -u)" -ne 0 ]; then
  if ! command -v sudo >/dev/null 2>&1; then
    echo "Install dependencies as root or install sudo first." >&2
    exit 1
  fi
  exec sudo "$SCRIPT_PATH" "$@"
fi

if [ ! -r /etc/os-release ]; then
  echo "Cannot identify this Linux distribution; expected Linux Mint or Ubuntu." >&2
  exit 1
fi
. /etc/os-release
case "${ID:-} ${ID_LIKE:-}" in
  *linuxmint*|*ubuntu*) ;;
  *)
    echo "This helper supports Linux Mint and Ubuntu only (detected: ${PRETTY_NAME:-unknown})." >&2
    exit 1
    ;;
esac

if ! command -v apt-get >/dev/null 2>&1; then
  echo "apt-get was not found; this helper requires Linux Mint or Ubuntu." >&2
  exit 1
fi

export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y xvfb xauth x11-utils xfce4 xfce4-screensaver dbus-daemon dbus-x11

cat <<'EOF'
Xvfb/Xfce runtime dependencies installed.
Next, as the normal TailRemote user, run:
  sudo loginctl enable-linger "$USER"
  systemctl --user enable --now tailremote-xvfb.service
EOF
