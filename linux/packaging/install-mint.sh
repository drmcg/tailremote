#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

if [ "$(id -u)" -eq 0 ]; then
  if [ -n "${SUDO_USER:-}" ]; then
    exec sudo -u "$SUDO_USER" -- "$SCRIPT_DIR/install-mint.sh" "$@"
  fi
  echo "Run this installer as your normal desktop user; it uses sudo internally to copy the files." >&2
  exit 1
fi
SUDO=sudo

if [ ! -d "$SCRIPT_DIR/usr/bin" ]; then
  echo "Archive layout is invalid: usr/bin not found" >&2
  exit 1
fi

ACTIVE_XVFB=0
ACTIVE_HOST=0
if command -v systemctl >/dev/null 2>&1; then
  if systemctl --user is-active --quiet tailremote-xvfb.service; then
    ACTIVE_XVFB=1
    systemctl --user stop tailremote-xvfb.service
  fi
  if systemctl --user is-active --quiet tailremote-host.service; then
    ACTIVE_HOST=1
    systemctl --user stop tailremote-host.service
  fi
fi

if ! $SUDO cp -a "$SCRIPT_DIR/usr/." /usr/; then
  echo "Install copy failed. If TailRemote was launched manually, stop it and rerun this installer." >&2
  exit 1
fi
if command -v update-desktop-database >/dev/null 2>&1; then
  $SUDO update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
fi
if [ "$ACTIVE_XVFB" -eq 1 ] || [ "$ACTIVE_HOST" -eq 1 ]; then
  systemctl --user daemon-reload
  if [ "$ACTIVE_XVFB" -eq 1 ]; then
    systemctl --user start tailremote-xvfb.service
  else
    systemctl --user start tailremote-host.service
  fi
fi

printf '%s\n' "TailRemote installed. Start it with: tailremote up"
printf '%s\n' "For a Cinnamon/X11 session, log out and back in if X11 input support was just enabled."
printf '%s\n' "For a monitorless host, run $SCRIPT_DIR/install-mint-xvfb-deps.sh, then enable tailremote-xvfb.service."
