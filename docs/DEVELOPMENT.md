# Development, Packaging & Testing

This document covers building TailRemote from source, signing/notarizing macOS releases, and running end-to-end tests.

---

## Build from Source

### macOS
Requires Xcode Command Line Tools (Swift 5.10+) on Apple Silicon (macOS 13.0+):

```sh
./macos/install.sh
open ~/Applications/TailRemote.app
```

This builds `TailRemote.app`, installs it to `~/Applications/TailRemote.app`, and symlinks the CLI to `/opt/homebrew/bin/tailremote`.

Settings are persisted in `~/Library/Application Support/TailRemote/settings.json`.

### Windows
Requires CMake 3.24+ and Visual Studio 2022 Build Tools. See [windows/README.md](../windows/README.md) for full Windows setup and build instructions:

```powershell
.\windows\build.ps1 -Architecture x64
```

### Omarchy / Arch Linux
Requires CMake, Ninja, GCC, `wayland`, `wayland-protocols`, `libpipewire`, `wl-clipboard`, and `curl`:

```sh
./tailrtc/scripts/build_mbedtls_min.sh
cmake -S linux -B linux/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build
ctest --test-dir linux/build --output-on-failure
```

### Linux Mint / Ubuntu (Wayland or X11)
Install the build dependencies:

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config \
  libwayland-dev libwayland-bin wayland-protocols \
  libpipewire-0.3-dev libssl-dev libcurl4-openssl-dev \
  libx11-dev libxtst-dev wl-clipboard

cmake -S linux -B linux/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build linux/build
ctest --test-dir linux/build --output-on-failure
sudo install -Dm755 linux/build/tailremote /usr/bin/tailremote
```

Mint Cinnamon X11 sessions use X11 capture and XTest input. Build release binaries on Ubuntu 22.04 (glibc 2.35) or older to keep them compatible with supported Mint releases; do not build them on the newest Ubuntu runner. Wayland sessions require the compositor to provide `zwlr-screencopy-v1`.

For a monitorless Mint host, the release archive includes an **opt-in, separate Xvfb + Xfce desktop**. It is not a virtual output inside Cinnamon; it creates a fixed-size, software-rendered desktop that TailRemote can capture and control. The bundled dependency helper installs the optional runtime packages, then enable the user service:

```sh
./install-mint-xvfb-deps.sh
sudo loginctl enable-linger "$USER"
systemctl --user enable --now tailremote-xvfb.service
```

The default size is 1920x1080. To customize it, run `systemctl --user edit tailremote-xvfb.service` and add `[Service]` followed by `Environment=TAILREMOTE_XVFB_SIZE=2560x1440`, then run `systemctl --user restart tailremote-xvfb.service`. The Xfce session starts automatically and locks on startup; unlock it in the viewer with the Linux account password. If the viewer logs out, the service creates and locks a fresh session automatically. This session runs with the same Unix user permissions, so protect the account with a strong password and secure TailRemote access with Tailscale ACLs; do not expose the viewer URL publicly. Use `systemctl --user status tailremote-xvfb.service` and `journalctl --user -u tailremote-xvfb.service` for diagnostics. Do not also start `tailremote-host.service` for the Cinnamon session; the Xvfb service starts its own host process. Xvfb is software-rendered, has no monitor/GPU acceleration guarantees, and does not provide Cinnamon's existing desktop, clipboard integration, or TailRemote's dynamic resize/add-display API.

### Slim WebRTC Source Build (macOS Benchmark / Receiver Harness Only)
Production macOS, Windows, and Linux builds use the in-tree C `tailrtc/` engine. If you want to run the macOS head-to-head `MediaTransport` benchmark against libwebrtc M158 as a reference receiver:

```sh
# macOS: build slim WebRTC.xcframework for the reference receiver / benchmark harness
./scripts/webrtc/build-macos.sh
TAILREMOTE_WEBRTC_LOCAL_PATH=/path/to/WebRTC.xcframework swift test --package-path macos
```

---

## Packaging & Notarization (macOS Release)

To build a signed `.dmg` and `.zip` for distribution (requires a `Developer ID Application` certificate):

```sh
# One-time setup for Apple notarization credentials
xcrun notarytool store-credentials tailremote \
  --apple-id <your-apple-id> \
  --team-id <YOUR_TEAM_ID> \
  --password <app-specific-password>

# Build, sign with hardened runtime, notarize, and staple
NOTARY_PROFILE=tailremote ./macos/release.sh
```

Output artifacts are written to `macos/dist/`.

---

## End-to-End Tests

With a virtual display active on macOS, run the visual input fixture on the host:

```sh
swift tests/e2e/input-fixture.swift
```

On the viewer machine (Chrome + Node.js 22+):

```sh
HEADED=1 node tests/e2e/viewer.mjs "$HOST_URL/display/virtual" --fixture
```