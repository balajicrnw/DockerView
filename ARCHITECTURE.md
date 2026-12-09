# DockView — Architecture & Working Guide

**DockView** is a native Ubuntu desktop application built with **C++17**, **Qt 6 (Qt Quick / QML)**, and **CMake** for managing a local Docker Engine directly through `/var/run/docker.sock` — without Docker Desktop, KVM, Electron, or an internet connection.

---

## 1. Layered Architecture

DockView strictly separates the QML presentation layer from Docker Engine communication. QML never accesses `/var/run/docker.sock` or spawns system commands directly.

```text
┌───────────────────────────────────────────────────────────────────┐
│                      QML UI Layer (Qt Quick)                      │
│  Main.qml, Sidebar, Dashboard, Containers, Logs, Terminal,        │
│  Images, Volumes, Networks, Compose, ActionButton, InspectDrawer  │
└─────────────────────────────────┬─────────────────────────────────┘
                                  │ Q_PROPERTY / Q_INVOKABLE / Signals
                                  ▼
┌───────────────────────────────────────────────────────────────────┐
│              ViewModels & QAbstractListModel Layer                │
│  DashboardViewModel, ContainerListModel, LogListModel,            │
│  TerminalViewModel, ImageListModel, VolumeListModel,              │
│  NetworkListModel, ComposeProjectModel, NotificationManager       │
└─────────────────────────────────┬─────────────────────────────────┘
                                  │ Async Qt Signals & Callbacks
                                  ▼
┌───────────────────────────────────────────────────────────────────┐
│                      Domain Services Layer                        │
│  SystemHealthService, ContainerService, StatsService,             │
│  LogStreamService, ExecTerminalService, ImageService,             │
│  VolumeService, NetworkService, ComposeService                    │
└───────────────────┬─────────────────────────────┬─────────────────┘
                    │ HTTP/1.1 over AF_UNIX       │ QProcess (CLI)
                    ▼                             ▼
┌───────────────────────────────────┐   ┌───────────────────────────┐
│         DockerApiClient           │   │   docker compose plugin   │
│  UnixSocketClient (QLocalSocket)  │   │  (start/stop/logs/config) │
└───────────────────┬───────────────┘   └─────────────┬─────────────┘
                    │                                 │
                    └──────────────┬──────────────────┘
                                   ▼
                        /var/run/docker.sock
                       (Local Docker Engine)
```

---

## 2. How DockView Communicates with Docker Engine

### 2.1 Unix Domain Socket HTTP/1.1 Client (`src/docker/UnixSocketClient.*`)
Because Qt's `QNetworkAccessManager` is designed for TCP/HTTP URLs rather than raw `AF_UNIX` streaming and socket upgrades, DockView implements an asynchronous HTTP/1.1 client on top of `QLocalSocket`:

1. **Standard REST Requests (`sendRequest`):**
   * Opens a `QLocalSocket` connection to `/var/run/docker.sock`.
   * Sends an HTTP/1.1 request (`GET`, `POST`, or `DELETE`) with `Host: localhost` and `Connection: close`.
   * Parses the HTTP status code, headers, `Content-Length`, and `Transfer-Encoding: chunked` payloads.
   * Detects missing sockets (`ServerNotFoundError` / `ConnectionRefusedError`) and permission errors (`SocketAccessError` when the user is not in the `docker` group) without invoking `sudo`.
2. **Long-Lived Streaming (`UnixSocketStream` via `openStream`):**
   * Keeps the socket open with `Connection: keep-alive` and incrementally decodes `Transfer-Encoding: chunked` frames as bytes arrive.
   * Used for real-time container log tailing (`logs?follow=1`) and image pull progress (`POST /images/create`).

### 2.2 Docker Engine REST Endpoints (`src/docker/DockerApiClient.*`)

| Feature | Service | Docker Engine API Endpoint |
| :--- | :--- | :--- |
| Health & Engine Info | `SystemHealthService` | `GET /_ping`, `GET /info` |
| Container Listing & Inspect | `ContainerService` | `GET /containers/json?all=true`, `GET /containers/{id}/json` |
| Container Lifecycle | `ContainerService` | `POST /containers/{id}/start\|stop\|restart\|pause\|unpause`, `DELETE /containers/{id}` |
| CPU, Memory & Disk Stats | `StatsService` | `GET /containers/{id}/stats?stream=false`, `GET /system/df` |
| Live Log Streaming | `LogStreamService` | `GET /containers/{id}/logs?follow=1&stdout=1&stderr=1&timestamps=1&tail=...` |
| Interactive Shell | `ExecTerminalService` | `POST /containers/{id}/exec` + `POST /exec/{execId}/start` (`Upgrade: tcp`) |
| Images | `ImageService` | `GET /images/json`, `GET /images/{id}/json`, `GET /images/{id}/history`, `DELETE /images/{id}`, `POST /images/create` (Online), `GET /images/search` (Online) |
| Volumes | `VolumeService` | `GET /volumes`, `GET /volumes/{name}`, `DELETE /volumes/{name}`, `POST /volumes/prune` |
| Networks | `NetworkService` | `GET /networks`, `GET /networks/{id}`, `POST /networks/create`, `DELETE /networks/{id}` |

### 2.3 Log Stream Demultiplexing (`LogStreamService`)
* For non-TTY containers, Docker Engine multiplexes `stdout` and `stderr` using an 8-byte header per frame:
  * Byte `0`: stream type (`1` = `stdout`, `2` = `stderr`)
  * Bytes `1..3`: zero padding
  * Bytes `4..7`: big-endian `uint32` payload length
* `LogStreamService::demuxDockerStream` inspects the stream header, separates `stdout` and `stderr`, parses optional RFC3339 timestamps, and falls back to raw line splitting if the container was started with `Tty: true`.
* `LogListModel` stores lines in a `std::deque` capped at **10,000 lines** (`MaxBufferedLines`) to keep memory bounded. **Clear Logs** only clears this UI ring buffer and never deletes Docker's log files or stops the container.

### 2.4 Interactive Terminal (`ExecTerminalService`)
1. Sends `POST /containers/{id}/exec` with `AttachStdin: true`, `AttachStdout: true`, `AttachStderr: true`, `Tty: true`, and `Cmd` running `/bin/bash` if present, falling back to `/bin/sh`.
2. Opens a `QLocalSocket` and sends `POST /exec/{execId}/start` with `Connection: Upgrade` and `Upgrade: tcp`.
3. Once the HTTP response headers are skipped, the socket becomes a raw bidirectional TTY stream for commands and `Ctrl+C` (`0x03`).

### 2.5 Docker Compose (`ComposeService`)
* **Project Discovery:** Reads `com.docker.compose.project`, `com.docker.compose.service`, `com.docker.compose.project.config_files`, and `com.docker.compose.project.working_dir` labels from containers returned by `/containers/json?all=true`. **It does not scan or crawl your filesystem.**
* **Operations:** Runs `docker compose -p <project> [-f <config>] start|stop|restart|logs|config` asynchronously via `QProcess` when triggered by the user.

---

## 3. Reliability, Anti-Spam Locking & UI State

* **Non-Blocking UI:** All socket I/O, JSON parsing, and `QProcess` calls run asynchronously on Qt's event loop.
* **Anti-Spam Action Locking:**
  * `ContainerService` tracks in-flight actions per container ID (`m_pendingActions`). Duplicate clicks on `Start`, `Stop`, `Restart`, `Pause`, `Resume`, or `Remove` are ignored until the API call completes.
  * `ContainerListModel` exposes `busy` and `pendingAction` roles so row buttons disable immediately, show an inline spinner pill (`Starting...`, `Stopping...`, etc.), and re-enable on completion or error.
  * `ComposeService` and `ComposeProjectModel` apply the same per-project `busy` locking.
* **Refresh Loading State:** Every page's `Refresh` button binds to its model's `loading` property, disabling itself and displaying a spinner while a fetch is in flight.
* **Error Handling:** API/socket failures surface via non-blocking toast notifications (`NotificationManager`), a persistent top `StatusBanner` for Engine/socket errors, and an inline dismissible error bar on the Containers page.

---

## 4. Security & Privacy

* **100% Local Operation:** All container, volume, network, log, terminal, and Compose management happens locally over `/var/run/docker.sock`.
* **Zero Telemetry:** No analytics, tracking, or background external network calls.
* **Explicit Online Operations:** Only **Pull Image** and **Registry Search** on the Images page require internet access (clearly badged `Online`), and fail gracefully when offline.
* **No Silent Privilege Escalation:** Never invokes `sudo`. If `/var/run/docker.sock` returns a permission error, DockView instructs the user to add their account to the `docker` group.

---

## 5. Folder Structure

```text
Docker UI/
├── CMakeLists.txt
├── ARCHITECTURE.md
├── packaging/
│   ├── dockview.desktop
│   └── icons/dockview.svg
├── src/
│   ├── main.cpp
│   ├── app/          # ClipboardHelper, NotificationManager
│   ├── docker/       # DockerTypes, UnixSocketClient, DockerApiClient
│   ├── services/     # SystemHealth, Container, Stats, LogStream, ExecTerminal, Image, Volume, Network, Compose
│   ├── models/       # ViewModels & QAbstractListModel subclasses
│   └── qml/          # Theme, reusable components, and 8 feature pages
└── tests/            # Qt Test unit tests (SmokeTest, HttpParserTest, ContainerParserTest, LogParserTest)
```

---

## 6. Build, Test & Packaging

```bash
# Configure & Build (Release)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build

# Run Unit Tests
ctest --test-dir build --output-on-failure

# Build Ubuntu .deb Package
(cd build && cpack -G DEB)

# Install .deb Package
sudo apt install ./build/dockview_0.1.0_amd64.deb
```
