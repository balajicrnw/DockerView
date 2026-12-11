# DockView

**DockView** is a native Ubuntu desktop application for managing a local **Docker Engine** directly through `/var/run/docker.sock` — built with **C++17**, **Qt 6 (Qt Quick / QML)**, and **CMake**.

It runs directly on Linux with **no Docker Desktop**, **no Electron**, **no KVM/VM**, and **no internet connection required** after installation.

---

## Features

* **Dashboard:** Live KPI cards (total/running/stopped/paused containers, images, volumes, networks), Docker Engine status & version, CPU/Memory/Disk usage, top resource-consuming containers, and a pausable 3-second auto-refresh.
* **Containers:** Dense sortable table with instant search (`Ctrl+F`), status filters, multi-select bulk actions, per-container anti-spam action locking with inline loading spinners, confirmation dialogs for destructive actions, and a slide-over JSON **Inspect** drawer.
* **Dedicated Log Viewer:**
  * Real-time `stdout`/`stderr` streaming with **ANSI color & font styling** (bold/dim/colors).
  * Bounded **10,000-line ring buffer**, selectable tail (`100` / `500` / `2000` / `all`), timestamps toggle, auto-scroll, `stdout`/`stderr` filter, and search.
  * **Copy All**, **Copy Selected**, **Clear Logs** (clears UI buffer only without deleting Docker logs or stopping the container), **Pause / Resume**, **Refresh**, and **Download Logs** (`.log` / `.txt`).
* **Interactive Terminal:** Execute interactive shell sessions inside running containers (`/bin/bash` with automatic `/bin/sh` fallback).
* **Images:** Local image list with **Layers** and **Inspect** drawers, plus clearly badged **Online** Pull and Docker Hub Registry Search with graceful offline error handling.
* **Volumes & Networks:** Separate pages with Inspect drawers, **Prune Unused Volumes** (explicit confirmation), and **Create / Remove Network**.
* **Docker Compose:** Auto-detects Compose projects from container labels (no filesystem crawling) and supports **Up**, **Start**, **Stop**, **Restart**, **Logs**, and **Config** — including **`--profile`** flags directly in the UI.
* **Privacy & Offline-First:** 100% local communication over `/var/run/docker.sock`, zero telemetry, and no silent `sudo`.

---

## Requirements

* **OS:** Ubuntu Linux (tested on Ubuntu 26.04 LTS `amd64`)
* **Docker:** Docker Engine (`dockerd`) with `/var/run/docker.sock` accessible to your user (add your user to the `docker` group: `sudo usermod -aG docker $USER`, then log out and back in)
* **Optional:** `docker compose` v2 plugin for Compose project actions

---

## Installation (`.deb`)

Download or build `dockview_0.1.0_amd64.deb` and install:

```bash
sudo apt install ./dockview_0.1.0_amd64.deb
```

Launch **DockView** from the Ubuntu Applications menu or by running:

```bash
dockview
```

---

## Building from Source

### 1. Install Build Dependencies (Ubuntu)

```bash
sudo apt update && sudo apt install -y \
  build-essential \
  cmake \
  ninja-build \
  qt6-base-dev \
  qt6-declarative-dev \
  qml6-module-qtquick \
  qml6-module-qtquick-controls \
  qml6-module-qtquick-layouts \
  qml6-module-qtquick-window \
  qml6-module-qtquick-dialogs
```

### 2. Configure, Build & Test

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
ctest --test-dir build --output-on-failure
```

### 3. Run or Package `.deb`

```bash
# Run directly
./build/dockview

# Or build the .deb installer
(cd build && cpack -G DEB)
```

---

## Architecture

See [ARCHITECTURE.md](ARCHITECTURE.md) for details on the layered C++/QML design, `/var/run/docker.sock` HTTP/1.1 client, log stream demultiplexer, and security model.

---

## Reporting Bugs & Contributing

Contributions, bug reports, and feature ideas are welcome!

### Reporting a Bug
Please open a GitHub Issue and include:
1. Your **Ubuntu version**, **Qt 6 version**, and **Docker Engine version** (`docker --version`).
2. Clear steps to reproduce the issue.
3. Any error message shown in DockView's status banner/toasts or terminal output.

### Submitting a Pull Request
1. Fork the repository and create a feature branch (`git checkout -b fix/my-change`).
2. Make your changes following the existing C++17 / QML separation (keep Docker socket I/O in `src/docker/` and `src/services/`, never in QML).
3. Build and verify all unit tests pass:
   ```bash
   cmake --build build && ctest --test-dir build --output-on-failure
   ```
4. Open a Pull Request describing what changed and why.

---

## License

Add your preferred open-source license file (e.g. `MIT` or `GPL-3.0`) in `LICENSE` before publishing.
