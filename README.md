# RouteForge

**A C++23 Network Routing and Traffic Simulation Platform**

RouteForge is an object-oriented network simulation platform that models router communication, link-state routing, network failures, packet transmission, and congestion. It combines a C++ simulation engine with a real-time React visualization to demonstrate how network infrastructure behaves under normal operating conditions and simulated network stress.

The project implements an OSPF-inspired link-state routing approach, Dijkstra's shortest-path algorithm, heartbeat-based failure detection, Link-State Advertisement (LSA) flooding, and a discrete-event packet simulation engine.

---

## Features

### Network Topology Management
- Load network topologies from external configuration files.
- Represent routers and physical connections using object-oriented C++ classes.
- Support networks of varying sizes and configurations.
- Activate and deactivate network links during simulation.
- Inspect router connections, link properties, and network statistics.

### Routing Algorithms

RouteForge supports two routing approaches:

**Static Routing**
- Calculates shortest paths using the network's current centralized topology.
- Uses Dijkstra's shortest-path algorithm.
- Generates routing tables for network routers.
- Excludes unavailable links when calculating paths.

**Dynamic Routing**
- Uses a distributed, link-state-inspired routing approach.
- Maintains an independent topology database at each router.
- Detects link failures through heartbeat requests and responses.
- Distributes topology updates through Link-State Advertisements (LSAs).
- Recalculates routing tables using each router's locally maintained topology database.

**Routing Modes**
- Manual mode allows users to initiate heartbeat checks and observe routing updates.
- Automatic mode periodically performs heartbeat checks using a background controller.
- Routing operations are synchronized to protect shared network state.

### Packet Traffic Simulation

RouteForge includes a discrete-event simulation engine for modeling data transmission across the network.

- Generate traffic loads between selected source and destination routers.
- Configure packet count, packet size, and packet injection interval.
- Forward packets across multiple routers using routing tables.
- Track individual packet movement through the network.
- Model transmission time using link bandwidth.
- Account for propagation delay.
- Track packet delivery, packet loss, and end-to-end latency.
- Support multiple independent traffic loads.

### Queue Management and Congestion

Each router maintains a separate outgoing FIFO queue for each network interface.

The queue management system includes:
- Per-interface output queues.
- Configurable queue capacity in bytes.
- Drop-tail buffer management.
- Packet drops when queue capacity is exceeded.
- Queue utilization monitoring.
- Directional transmission tracking.
- Congestion visualization.

The default queue capacity is **64 KiB per interface**.

### Discrete-Event Simulation Engine

Rather than relying on a separate sleeping thread for every packet, RouteForge uses a centralized event-driven simulation model.

The engine schedules and processes events such as:
- Packet injection.
- Transmission completion.
- Packet arrival.

This approach allows the simulator to model transmission timing, packet forwarding, and queue activity using a shared simulation clock and event priority queue.

### Real-Time Network Visualization

RouteForge includes a web-based graphical interface built with React and `react-force-graph-2d`.

The visualization communicates with the C++ simulation engine through a WebSocket connection.

**Network Visualization**
- Displays routers as graph nodes and connections as links.
- Supports interactive router selection and inspection.
- Reflects active and failed network connections.
- Displays network topology and connection properties.

**Live Simulation**
- Animates packet movement across the network.
- Displays heartbeat and link-state activity.
- Visualizes queue utilization and congestion.
- Supports independently configurable visualization layers.
- Provides a live event log.

**Monitoring and Statistics**
- Displays packets delivered and dropped.
- Tracks traffic load statistics.
- Displays transmission latency.
- Monitors queue utilization and dropped packets.
- Provides dashboard views for network activity and performance.

---

## Technologies Used

| Technology | Purpose |
|---|---|
| C++23 | Core simulation engine |
| CMake | Build configuration |
| MinGW-w64 | Windows C++ compiler |
| Dijkstra's Algorithm | Shortest-path calculation |
| Catch2 | C++ testing framework |
| nlohmann/json | JSON serialization |
| WebSocket++ | WebSocket communication |
| Standalone Asio | Asynchronous networking support |
| React | Visualization frontend |
| Vite | Frontend development server |
| react-force-graph-2d | Interactive network graph |
| JavaScript | Frontend application logic |
| CSS | Visualization styling |

---

## Architecture

RouteForge is divided into two primary components:

### 1. C++ Simulation Engine

The backend is responsible for all network behavior and simulation logic.

Its responsibilities include:
- Network topology management.
- Router and link management.
- Static and dynamic routing.
- Heartbeat-based failure detection.
- LSA generation and propagation.
- Routing table generation.
- Packet forwarding.
- Queue management.
- Discrete-event scheduling.
- Traffic and performance statistics.

The C++ engine is the authoritative source of simulation state.

### 2. React Visualization

The frontend provides a graphical representation of the simulation.

It receives serialized simulation events and statistics from the C++ backend through WebSockets.

Its responsibilities include:
- Rendering the network topology.
- Animating packet movement.
- Displaying router and link information.
- Visualizing queue utilization.
- Presenting traffic statistics.
- Displaying simulation events.

The frontend does not independently simulate network behavior. It visualizes information produced by the C++ engine.

### Communication Flow

```text
       C++ Simulation Engine
                |
       Network and Routing
                |
       Packet Simulation
                |
       Event Serialization
                |
          WebSocket
                |
        React Frontend
                |
       Force-Directed Graph
                |
       Live Visualization
```

---

## Requirements

### Backend
- Windows 10 or Windows 11.
- C++23-compatible compiler.
- CMake.
- MinGW-w64 / MSYS2.
- Git.

### Frontend
- Node.js (LTS recommended).
- npm, included with Node.js.
- Modern web browser.

### Dependencies

The C++ project uses CMake FetchContent to retrieve its declared dependencies, including:

- Catch2 3.8.1
- nlohmann/json 3.12.0
- WebSocket++
- Standalone Asio 1.28.2

The frontend dependencies are managed through npm and the `visualization/package.json` file.

---

## Installation and Setup

### 1. Clone the Repository

```powershell
git clone https://github.com/PorebskiCode18/RouteForge.git
cd RouteForge
```

### 2. Install Build Tools

Install the following:

- [CMake](https://cmake.org/download/)
- [MSYS2](https://www.msys2.org/)
- [Git](https://git-scm.com/downloads)
- [Node.js](https://nodejs.org/)

Make sure the MinGW-w64 toolchain is installed and available under:

```text
C:\msys64\mingw64\bin\
```

The required compiler and build tools include:

```text
g++.exe
gcc.exe
mingw32-make.exe
```

### 3. Configure the C++ Project

From the RouteForge root directory, run:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM="C:/msys64/mingw64/bin/mingw32-make.exe" -DCMAKE_C_COMPILER="C:/msys64/mingw64/bin/gcc.exe" -DCMAKE_CXX_COMPILER="C:/msys64/mingw64/bin/g++.exe" "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
```

CMake will configure the project and retrieve its declared dependencies.

### 4. Build the Project

```powershell
cmake --build build -j 8
```

### 5. Run the Simulator

```powershell
.\build\main.exe
```

---

## Starting the React Visualization

The visualization runs independently from the C++ executable.

Open a second terminal and navigate to the visualization directory:

```powershell
cd visualization
```

Install frontend dependencies:

```powershell
npm install
```

Start the development server:

```powershell
npm run dev
```

Open the local address displayed by Vite, typically:

```text
http://localhost:5173/
```

**Important:** Keep both the C++ simulator and React development server running to receive live simulation updates. The backend provides the WebSocket connection used by the frontend.

On subsequent launches, `npm install` is not necessary unless frontend dependencies have changed. Simply run `npm run dev`.

---

## Using RouteForge

After launching the C++ executable, use the interactive console menu to control the simulation.

The main functionality includes:

| Operation | Description |
|---|---|
| Load Network | Load a topology configuration |
| View Network | Display routers and connections |
| Statistics | Display network statistics |
| Static Path | Calculate a shortest path |
| All Static Paths | Generate static routes |
| All Dynamic Paths | Calculate routes using local topology databases |
| Routing Table | Inspect router routing information |
| Topology Database | Inspect a router's local topology database |
| Deactivate Link | Simulate a network connection failure |
| Activate Link | Restore a network connection |
| Manual Heartbeats | Initiate failure detection |
| Switch Mode | Toggle manual and automatic routing |
| Output Mode | Toggle quiet and verbose output |
| Send Message | Send an individual data message |
| Generate Traffic Load | Configure and schedule packet traffic |
| Process Pending Traffic | Advance the discrete-event simulation |
| Traffic Statistics | Inspect traffic performance |

The React visualization can be used alongside the console to observe network activity in real time.

---

## Example Simulation Workflow

A typical simulation can be performed as follows:

1. Launch the C++ application.
2. Load a network topology.
3. Generate static or dynamic routing tables.
4. Start the React visualization.
5. Generate a traffic load between two routers.
6. Observe packet movement and queue utilization.
7. Deactivate a network link to simulate a failure.
8. Initiate heartbeat checks in manual mode, or allow automatic failure detection to run.
9. Observe LSA propagation and routing table updates.
10. Generate additional traffic to observe congestion and packet loss.
11. Review traffic statistics and network performance.

---

## Project Concepts Demonstrated

RouteForge combines several important computer science and networking concepts:

- Object-oriented programming.
- Graph data structures.
- Dijkstra's shortest-path algorithm.
- Distributed link-state routing.
- Heartbeat-based failure detection.
- Network topology databases.
- Link-State Advertisement flooding.
- Routing table construction.
- FIFO queue management.
- Drop-tail packet dropping.
- Bandwidth and propagation delay modeling.
- Discrete-event simulation.
- Multithreading and synchronization.
- WebSocket communication.
- JSON serialization.
- Real-time data visualization.

---

## Project Goals

RouteForge was developed to explore how network routing protocols and packet transmission systems operate through a configurable, interactive simulation.

The project emphasizes the relationship between routing decisions, physical network conditions, congestion, and packet delivery.

By combining a C++ networking engine with a real-time graphical interface, RouteForge provides a platform for experimenting with network failures, routing convergence, traffic loads, and congestion without requiring physical networking equipment.

---

## Author

**Damian Porebski**

- GitHub: [@PorebskiCode18](https://github.com/PorebskiCode18)

---

*RouteForge — Exploring network routing, communication, and performance through simulation.*
