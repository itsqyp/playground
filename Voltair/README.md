# Playground

Today 14 december is the day I finally cracked my medical exam. And a congratulation from a person that I never imagined in any possible situations. On this day I am done with my first playing. Voltair. Many More to come...

# Voltair

Voltair is a JavaScript-based systems engineering project exploring core concepts in data processing, concurrency, networking, data engineering, and distributed systems.

The project implements lightweight prototypes of several systems concepts using Node.js, built-in modules, and a small number of external packages.

## Features

### 1. Core Processing

- Text processing and concatenation.
- Custom Trie data structure.
- Data compression and decompression using Node.js `zlib`.

### 2. Memory Management and Concurrency

- Worker threads for parallel task execution.
- Shared memory using `SharedArrayBuffer`.
- Custom memory pool with preallocated slots.
- Mutex implementation using `Atomics`.

### 3. Networking

- HTTP server using Node.js built-in modules.
- gRPC communication using `@grpc/grpc-js` and `@grpc/proto-loader`.
- Dynamic port calculation based on ASCII values.

### 4. Data Engineering

- Partitioned hash join implementation.
- Hash-based partitioning.
- JSON Schema validation using Ajv.
- Analytics and partition statistics.

### 5. Voltair Stream

A lightweight event-streaming prototype inspired by Redpanda and Kafka.

- HTTP-based event broker.
- Topic management.
- Persistent append-only event logs using JSON Lines.
- Event producers and consumers.
- Consumer offset tracking and persistence.
- Resuming consumption after restarts.

### 6. Voltair Object Store

A local object-storage prototype inspired by Ceph.

- Store and retrieve binary objects.
- UUID-based object identification.
- Separate binary data and JSON metadata files.
- List objects in a bucket.
- Retrieve object metadata.
- Delete stored objects.

### 7. Event-Driven Integration

Voltair Core, Voltair Stream, and Voltair Object Store can operate independently or participate in an integrated workflow.

The optional pipeline:

1. Voltair processes and compresses input data.
2. Publishes a `compression.completed` event.
3. A storage consumer receives the event.
4. The compressed result is stored in Voltair Object Store.
5. A `storage.completed` event is published.

Stream integration is optional and can be enabled using the `ENABLE_STREAM` environment variable.

## Project Structure

```text
Voltair/
├── data/
│   ├── topics/
│   ├── consumer-offsets/
│   └── objects/
├── proto/
│   └── voltair.proto
├── schemas/
│   ├── record.schema.json
│   └── analytics.schema.json
├── src/
│   ├── compression/
│   ├── data/
│   ├── memory/
│   ├── networking/
│   ├── storage/
│   ├── stream/
│   ├── structures/
│   ├── utils/
│   ├── workers/
│   └── index.js
├── sample1.txt
├── sample2.txt
└── package.json
```

Runtime data is stored locally and excluded from version control.

## Requirements

- Node.js
- npm

## Installation

Clone the repository and install dependencies:

```bash
git clone https://github.com/itsqyp/playground.git
cd Voltair
npm install
```

## Usage

### Run the Core Pipeline

```bash
npm start
```

### Run the gRPC Client

Start Voltair first, then execute:

```bash
npm run grpc-test
```

### Run Voltair Stream

Start the broker:

```bash
node src/stream/broker.js
```

### Run the Storage Consumer

```bash
node src/storage/storageConsumer.js
```

### Enable Event-Driven Integration

With the broker and storage consumer running, execute:

**PowerShell:**

```powershell
$env:ENABLE_STREAM = "true"
npm start
```

### Test Object Storage

```bash
node src/storage/testObjectStore.js
```

### Test Producer and Consumer

```bash
node src/stream/testProducerConsumer.js
```

## Technology Stack

- JavaScript
- Node.js
- Worker Threads
- SharedArrayBuffer and Atomics
- HTTP
- gRPC
- Protocol Buffers
- Apache-style JSON Schema validation using Ajv
- Node.js filesystem APIs
- zlib

## Project Scope

Voltair is an educational systems engineering project. Its distributed systems components are simplified, single-machine prototypes designed to demonstrate underlying concepts.

Voltair Stream does not provide production-grade replication or fault tolerance. Voltair Object Store does not implement distributed storage or data replication.

The focus is on understanding and implementing the fundamental ideas behind these systems rather than reproducing their full production architectures.

## License

This project is licensed under the [MIT License](LICENSE).

Copyright (c) 2026 Md. Abir Ebna Anowar.
