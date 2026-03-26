# 🚀 Flux 2.0: Distributed System Engine

This document serves as a comprehensive overview of the incredible distributed computing architecture we built from the ground up, the technologies we integrated, and the core computer science concepts applied throughout the project.

---

## 🏗️ What The Application is Doing

**Flux 2.0** is a highly scalable, distributed Master-Worker engine designed to execute tasks across a fleet of independent computers (or containers). It operates via a central nervous system consisting of:

1. **The Async Master Server**: A high-performance C++ backend that listens for incoming connections. It coordinates the fleet, validates tokens, and manages assignments without blocking its main execution threads.
2. **The Telemetry Fleet (\`Workers\`)**: Autonomous worker nodes that establish constant communication with the Master. They repeatedly beam 10-second \`ALIVE\` heartbeats and synchronize massive buffered execution logs. 
3. **Thread-Safe SQLite State Persistence**: The Master stores the entire network's state into a local database file natively using standard SQL. This allows the master to survive reboots seamlessly while keeping tabs on exactly which workers are alive.
4. **The Ghost Reaper**: A background thread spinning inside the Master that perpetually sweeps the SQLite database every second, automatically pruning workers whose heartbeats have timed out into a \`DEAD\` state.
5. **The React WebSocket Dashboard**: A live, glassmorphic UI tracking the entire fleet. The C++ Master continuously streams a JSON array representing the SQLite database over a dedicated WebSocket, seamlessly hydrating the React state and turning disconnected workers blood-red instantly without a page refresh!
6. **Distributed Cluster Containment**: The entire stack is completely containerized inside an orchestrating \`docker-compose\` cluster, cleanly spinning up 1 master and 3 workers running on their own private software bridge.

---

## 🛠️ List of Technologies Used

* **C++ (17)**: The high-speed, core systems language powering the Master and Workers.
* **Basic Sockets (Berkeley/Winsock)**: We initially used raw TCP sockets under the hood before natively abstracting them away.
* **gRPC & Protocol Buffers (Protobuf)**: Google's ultra-fast Remote Procedure Call framework used for the rigid Master-Worker communication contracts.
* **SQLite3 (Native C Bindings)**: The serverless database engine injected securely into the C++ runtime.
* **Crow Web Framework (`crow.h`)**: The lightning-fast C++ microframework holding our multi-threaded WebSocket broadcast loop.
* **JSON for Modern C++ (`nlohmann::json`)**: A highly intuitive header library for executing C++ serialization.
* **Python (Polyglot Mocking)**: Quickly spun up to simulate backend bounds (`websockets` / `grpcio` tools) without compilation limits.
* **React 18 & Tailwind CSS**: Frontend UI components, State Hooks, and dynamic CSS classes served over a frictionless standalone HTML payload.
* **CMake & vcpkg**: Modern C++ build system generators used to orchestrate third-party source packages.
* **Docker & Docker Compose**: Complete virtualization schemas for simulating enterprise cloud deployments.

---

## 🧠 Advanced Concepts You Learned

1. **The Polling vs Event-Driven Paradigm**: Recognizing the shift from standard while-loops holding `recv()` blocks, into blazing-fast **Asynchronous Completion Queues (cq_)** driven by gRPC state machines (`CREATE, PROCESS, FINISH`).
2. **Fencing Tokens (Split-Brain Prevention)**: A crucial distributed systems concept. You learned that if a task takes too long, the Master might presume the worker died and re-assign the task. If the "Zombie" worker wakes up and tries to report a success to the database, the Master outright rejects it by validating that the integer `FenceToken` version no longer perfectly matches.
3. **Log Batching (I/O Optimization)**: Understanding that blasting thousands of tiny networking strings across TCP per millisecond destroys network bandwidth. By guarding a `std::vector` inside the worker using a `std::mutex`—and flushing it entirely over gRPC only at intervals—drastically scales throughput.
4. **State Upserts in SQL**: Creating an `ON CONFLICT(ID) DO UPDATE` query so workers don't repeatedly inflate the database with rows every 2 seconds, but rather elegantly mutate their specific `LastSeen` UNIX Epoch bounds.
5. **Concurrent Background Reaping**: Abstracting infinite `while(true)` loops into securely detached `std::thread` instances so they can manipulate shared database states without lagging the core RPC ingestion loop.

---

## 📚 Topics to Study to Understand the Full Project

To truly master everything we constructed, diving into these specific fields of Computer Science will solidify your architecture skills:

1. **C++ Concurrency in Practice** 
   - Study `std::thread`, `std::mutex`, `std::lock_guard`, and `std::atomic`. Understand race conditions and why we had to lock `clients_` before pushing WebSocket strings.
2. **Distributed Systems Theory** 
   - Look into the **CAP Theorem** (Consistency, Availability, Partition Tolerance).
   - Research consensus algorithms like **Raft** or **Paxos** (how major cloud providers determine who the "Master" node actually is if it crashes).
3. **Advanced gRPC Concepts**
   - We used an Unary RPC (One request, One Response). Study **Bi-Directional Streaming** so the Worker can hold an open "pipe" explicitly for constantly feeding Task terminal output straight into the database without creating a new request.
4. **Modern C++ Lifecycle (RAII or Resource Acquisition Is Initialization)**
   - Understand why we wrapped the database pointer inside a `~DbManager()` destructor using `sqlite3_close()`, ensuring we never leak memory when the server abruptly exits.
5. **Docker Networking & Toolchains** 
   - Study how `CMakeLists.txt` interacts with `vcpkg` conceptually, and how `docker-compose` bridges isolated `flux-net` namespaces allowing a container named `flux-worker-1` to inherently know how to ping `flux-master` without IP addresses.
