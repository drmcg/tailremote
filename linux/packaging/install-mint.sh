#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

if [ "$(id -u)" -eq 0 ]; then
  SUDO=
else
  SUDO=sudo
fi

if [ ! -d "$SCRIPT_DIR/usr/bin" ]; then
  echo "Archive layout is invalid: usr/bin not found" >&2
  exit 1
fi

$SUDO cp -a "$SCRIPT_DIR/usr/." /usr/
if command -v update-desktop-database >/dev/null 2>&1; then
  $SUDO update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
fi

printf '%s\n' "TailRemote installed. Start it with: tailremote up"
printf '%s\n' "For a Cinnamon/X11 session, log out and back in if X11 input support was just enabled."
printf '%s\n' "For a monitorless host, run $SCRIPT_DIR/install-mint-xvfb-deps.sh, then enable tailremote-xvfb.service."
