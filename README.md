# PC Resource Monitor

Test assignment for the kvadraOS Desktop team 4.
Minimal Linux desktop-like web application for displaying PC resource usage.

## What is implemented

### Backend
- Collects system metrics from Linux `/proc` and `/proc/loadavg`, including:
    - CPU usage
    - load average
    - uptime
    - memory information
    - per-core CPU metrics
    - process list
- Uses `Boost.Asio` / `Boost.Beast` for the HTTP server and `nlohmann/json` for JSON serialization.
  
- The HTTP server is built on Boost.Asio `io_context` -
the event loop responsible for asynchronous I/O — and can be run
in multiple threads for concurrent connection handling.

- Exposes metrics through an HTTP API endpoint:
    - `GET /api/metrics`
- Serves the frontend static files from the same server:
    - `/`
    - `/styles.css`
    - `/dist/main.js`

![Application screenshot](assets/Screenshot.png)

### Frontend (HTML + CSS + TypeScript)
- Single-page UI with a minimal dashboard layout
- Periodically requests metrics from the backend with `fetch()`
- Shows live system data and a formatted memory snapshot
- Built with plain TypeScript without a UI framework

## Requirements
- C++20 compiler
- CMake 3.14+
- Boost libraries
- Node.js and npm

## Build from scratch

### 1. Install frontend dependencies
```bash
cd frontend
npm install
```

### 2. Build the TypeScript frontend
```bash
npx tsc -p tsconfig.json
```

This creates `frontend/dist/main.js`.

### 3. Build the backend
Run from the project root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### 4. Run the application
Start the backend from the project root so it can find the frontend files:

```bash
./build/kvadraOSDesktopTeam2
```

Open in browser:

```text
http://127.0.0.1:8080/
```