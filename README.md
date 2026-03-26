# 🚀 Flux 2.0: Distributed System Engine

Flux 2.0 is a highly scalable, distributed Master-Worker execution engine designed completely from the ground up to orchestrate tasks across a fleet of independent computing nodes continuously.

<p align="center">
  <img src="./assets/demo_dashboard.png" alt="Flux 2.0 Dashboard Connected" width="800"/>
</p>

## ✨ Interactive Demo

The system utilizes an automated C++ (or Python Mock) backend that streams real-time status data over WebSockets directly into a glassmorphic React Dashboard. Workers send 2-second heartbeats dynamically updating their Epoch last-seen indicators without ever refreshing the page!

<p align="center">
  <img src="./assets/demo_dashboard.webp" alt="Live WebSocket Hydration" width="800"/>
</p>

---

## 🏗️ Architecture & Concepts

It operates via a central nervous system consisting of:

1. **The Async Master Server**: A high-performance backend that listens for connections, manages worker assignments without blocking execution threads, and delegates execution instructions.
2. **The Telemetry Fleet (`Workers`)**: Autonomous worker nodes that establish constant communication and ping 10-second `ALIVE` heartbeats. 
3. **Thread-Safe SQLite State Persistence**: The Master stores network state into an SQLite database file. It tracks exactly which workers are alive across major reboots.
4. **The Ghost Reaper**: A background thread perpetually sweeping the database to automatically prune timing-out workers into a `DEAD` state safely.
5. **The React WebSocket Dashboard**: A live, seamlessly hydrating Tailwind CSS + React user-interface visualizing the entire fleet natively.
6. **Distributed Cluster Containment**: The entire C++ application scales automatically through `docker-compose` bridges.

## 🛠️ Technology Stack

* **C++ (17)**: The core systems language powering the Master and Workers.
* **gRPC & Protocol Buffers (Protobuf)**: Google's ultra-fast framework used for Master-Worker bi-directional streaming contracts.
* **SQLite3**: Serverless database state persistence injected securely into the daemon.
* **Crow Web Framework**: Fast C++ microframework holding our multi-threaded WebSocket broadcast payload.
* **JSON for Modern C++**: Swift `nlohmann::json` serialization.
* **React 18 & Tailwind CSS**: Frontend UI components dynamically responding via custom State Hooks.
* **Docker & Docker Compose**: Full virtualized topologies simulating enterprise private network bridging.

## 🚀 Getting Started

### 1. Build and Run the Cluster natively via Docker
Ensure you have Docker Desktop installed, then simply pull up the compose target:
```bash
docker-compose up --build
```
This isolates `flux-net` and spins up the Master routing layer with 3 synchronized fleet workers seamlessly pinging tasks over gRPC port `8081`.

### 2. Testing via Mock Endpoints
If native compilation cannot be reached, boot the mock Python servers spanning the local 8080/3000 bounds:
```bash
# Terminal 1: Starts mock websockets
venv/Scripts/python.exe mock_server.py

# Terminal 2: Connects mock gRPC workers
venv/Scripts/python.exe test_grpc.py

# Terminal 3: Hosts Dashboard UI
venv/Scripts/python.exe -m http.server 8000
```
Then navigate to `http://localhost:8000/dashboard.html` to issue new jobs manually!

---
*Developed with focus on Polling vs Event-Driven Paragidms, Log Batching APIs, Fencing Tokens, and Modern Resource Lifecycle Hooks (RAII).*
