# Cevix

Cevix is a modular C++ project that explores the software architecture of a distributed clock system. It focuses on clock management, TCP networking, data replication, and quorum-based operations.

## Technologies

- C++17
- Boost.Asio
- Bazel
- MSVC

## Implemented Features

### 1. Clock Engine

The clock engine provides the core time-management functionality.

- Retrieves UTC timestamps.
- Provides Unix timestamps in milliseconds.
- Supports start and stop operations.
- Tracks elapsed time using `std::chrono::steady_clock`.
- Uses mutexes to protect shared state.

### 2. TCP Clock Server

Implemented a TCP server using Boost.Asio.

- Accepts multiple client connections.
- Handles clock requests and returns UTC timestamps and elapsed time.
- Uses asynchronous networking.
- Handles client disconnections and connection errors.
- Retries unexpected accept errors.
- Supports graceful shutdown through operating-system signals.

### 3. Replication and Quorum

Implemented a replication system consisting of clock nodes and a coordinator.

**Clock Nodes**

- Store clock records.
- Maintain record versions.
- Reject older or duplicate-version writes.
- Support simulated availability and failure states.

**Replication Coordinator**

- Registers and manages replication nodes.
- Configures read and write quorum requirements.
- Performs quorum-based writes.
- Performs quorum-based reads.
- Selects the newest available record by version.
- Performs read repair to update stale replicas.

The quorum configuration uses:

| Parameter | Value | Description    |
| --------- | ----: | -------------- |
| N         |     3 | Total replicas |
| R         |     2 | Read quorum    |
| W         |     2 | Write quorum   |

The configuration satisfies the quorum intersection condition: R + W > N.

### 4. Networked Replication

Extended replication from in-memory nodes to nodes communicating over TCP.

**Replication Protocol**

- Uses a newline-delimited request and response protocol.
- Supports READ and WRITE requests.
- Serializes and parses clock records.
- Handles empty records, successful writes, and error responses.

**Replication Node Server**

- Runs an individual clock node as a standalone TCP server.
- Listens for incoming replication requests.
- Processes read and write operations.
- Returns serialized responses to clients.

**Remote Clock Node**

- Implements the common `ReplicationPeer` interface.
- Communicates with remote nodes through Boost.Asio TCP.
- Supports remote reads and writes.
- Allows the coordinator to interact with remote nodes using the same interface as local nodes.

**Replication Coordinator Executable**

- Registers three remote clock nodes.
- Connects to nodes through their configured TCP endpoints.
- Configures N=3, R=2, W=2.
- Generates and replicates clock records.
- Performs quorum reads and displays the latest record.

## Project Structure

```text
Cevix/
├── include/
│   ├── clock/
│   │   └── clock_engine.hpp
│   ├── network/
│   │   └── clock_server.hpp
│   └── replication/
│       ├── clock_node.hpp
│       ├── clock_record.hpp
│       ├── quorum_config.hpp
│       ├── replication_peer.hpp
│       ├── replication_cluster.hpp
│       └── network/
│           ├── replication_protocol.hpp
│           ├── replication_node_server.hpp
│           └── remote_clock_node.hpp
├── src/
│   ├── clock/
│   │   └── clock_engine.cpp
│   ├── network/
│   │   ├── clock_server.cpp
│   │   ├── clock_server_main.cpp
│   │   └── clock_client.cpp
│   └── replication/
│       ├── clock_node.cpp
│       ├── replication_cluster.cpp
│       └── network/
│           ├── replication_protocol.cpp
│           ├── replication_node_server.cpp
│           ├── replication_node_main.cpp
│           ├── replication_client.cpp
│           ├── remote_clock_node.cpp
│           └── replication_coordinator_main.cpp
├── tests/
│   ├── clock_engine_test.cpp
│   └── replication_cluster_test.cpp
├── MODULE.bazel
├── .bazelversion
├── BUILD.bazel
└── README.md
```

## Building

Cevix uses Bazel for building and testing.

Build the main clock application:

```powershell
bazelisk build //:cevix
```

Build the clock server:

```powershell
bazelisk build //:clock_server
```

Build the replication node:

```powershell
bazelisk build //:replication_node
```

Build the replication client:

```powershell
bazelisk build //:replication_client
```

Build the replication coordinator:

```powershell
bazelisk build //:replication_coordinator
```

## Testing

Run the clock engine tests:

```powershell
bazelisk test //:clock_engine_test
```

Run the replication cluster tests:

```powershell
bazelisk test //:replication_cluster_test
```

The replication cluster tests cover node registration, duplicate rejection, availability failures, quorum writes, quorum reads, newest-version selection, and read repair.

## Running Networked Replication

Start three independent replication node processes in separate terminals:

**Terminal 1**

```powershell
bazel-bin/replication_node.exe node-1 9001
```

**Terminal 2**

```powershell
bazel-bin/replication_node.exe node-2 9002
```

**Terminal 3**

```powershell
bazel-bin/replication_node.exe node-3 9003
```

Once all three nodes are running, execute the coordinator:

```powershell
bazel-bin/replication_coordinator.exe
```

The coordinator connects to the three nodes over TCP, performs a quorum write, and then performs a quorum read.

## Current Limitations

- Clock records are stored in memory and are lost when a node restarts.
- Remote node operations currently use synchronous TCP communication.
- The replication system does not implement leader election or consensus protocols.
- Version generation is currently handled by the coordinator.
- Networked replication has been implemented and the coordinator builds successfully; full end-to-end testing is the next validation step.

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
