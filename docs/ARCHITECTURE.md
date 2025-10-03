# System Architecture Documentation

## Overview

This system adopts the classic Pub/Sub (Publish-Subscribe) architecture, implementing a high-performance, scalable distributed message processing system.

## Core Components

### 1. Message Protocol Layer (common/)

#### Protocol.h
Defines all protocol constants:
- Message types (detection, subscribe, ping/pong, etc.)
- Topic names
- Protocol parameters (max message size, length prefix size, etc.)

#### Message.h/cpp
Implements message data structures and serialization:

```cpp
DetectionObject      // Single detection object
DetectionMessage     // Detection message
SubscribeMessage     // Subscribe message
MessageCodec         // Encoding/decoding utility
```

**Key Design:**
- Length-prefix protocol (4-byte big-endian)
- JSON serialization (extensible to Protobuf)
- Type-safe message structures

### 2. Server (server/)

#### Server.cpp - TCP Server
- Listens on specified port
- Accepts client connections
- Manages multi-threaded I/O context

**Threading Model:**
```
io_context (N threads)
    ├─ Accept Thread
    ├─ I/O Thread 1
    ├─ I/O Thread 2
    └─ I/O Thread N
```

#### Session.cpp - Connection Session
Each TCP connection corresponds to one Session instance.

**Lifecycle:**
```
connect → start() → doRead() ⟲
                  ↓
                  handleMessage()
                  ↓
           [subscribe/publish]
                  ↓
           Router.publish()
                  ↓
           doWrite() → send()
```

**Key Functions:**
- Asynchronous reading (async_read_some)
- Message framing (handles partial receives)
- Write queue management (prevents blocking)
- Automatic resource cleanup

#### Router.cpp - Message Routing
Maintains mapping from topics to subscribers.

**Data Structure:**
```cpp
unordered_map<string, unordered_set<shared_ptr<Session>>> subscriptions_
//            ^^^^^^   ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//            topic     all sessions subscribed to this topic
```

**Thread Safety:**
- Uses `std::mutex` to protect shared data
- Lock granularity: each operation locks independently

**Key Operations:**
1. `subscribe()` - Add subscription relationship
2. `publish()` - Broadcast message to all subscribers
3. `unsubscribeAll()` - Cleanup disconnected subscriptions

### 3. Producer (producer/)

Simulates data sources, periodically generating detection messages.

**Workflow:**
```
connect to server
    ↓
loop:
    generate random detection data
    ↓
    encode to JSON
    ↓
    send via TCP
    ↓
    sleep (1000ms / rate)
```

**Configurable Parameters:**
- `--source`: Data source identifier
- `--rate`: Message send rate (msg/s)
- `--host/port`: Server address

### 4. Qt Client (client-qt/)

#### ClientConnection.cpp - Network Layer
- Uses `QTcpSocket` to connect to server
- Asynchronous reading and message parsing
- Heartbeat mechanism (30-second interval)

**Signal-Slot Mechanism:**
```cpp
QTcpSocket::readyRead → onReadyRead() → processMessages()
                                              ↓
                                        handleMessage()
                                              ↓
                                    emit detectionReceived()
```

#### MainWindow.cpp - UI Layer
- Connection management interface
- Real-time data table
- Statistics display

**Update Mechanism:**
```
detectionReceived signal
    ↓
addDetectionToTable()
    ↓
update statistics
    ↓
QTimer (1s) → updateStatistics()
```

## Message Flow

### Complete Message Flow Diagram

```
┌─────────┐                  ┌─────────┐                  ┌─────────┐
│Producer │                  │ Server  │                  │ Client  │
└────┬────┘                  └────┬────┘                  └────┬────┘
     │                            │                            │
     │  1. connect                │                            │
     ├───────────────────────────>│                            │
     │                            │                            │
     │                            │  2. connect                │
     │                            │<───────────────────────────┤
     │                            │                            │
     │                            │  3. subscribe("detection") │
     │                            │<───────────────────────────┤
     │                            │                            │
     │                            │  4. ack                    │
     │                            │───────────────────────────>│
     │                            │                            │
     │  5. detection msg          │                            │
     ├───────────────────────────>│                            │
     │                            │                            │
     │                            │  6. detection msg (copy)   │
     │                            │───────────────────────────>│
     │                            │                            │
     │  7. detection msg          │                            │
     ├───────────────────────────>│  8. detection msg (copy)   │
     │                            │───────────────────────────>│
     │                            │                            │
```

### Data Flow Transformation

```
Producer side:
DetectionObject[] → DetectionMessage → JSON → [Length][Bytes]

Server side:
[Length][Bytes] → JSON → Router.publish() → [Length][Bytes]

Client side:
[Length][Bytes] → JSON → DetectionMessage → UI Display
```

## Concurrency Model

### Server Concurrency

**Boost.Asio's Proactor Pattern:**
```
Application                Asio                    OS
    │                       │                       │
    │  async_read_some()   │                       │
    ├─────────────────────>│   epoll_wait()       │
    │                       ├──────────────────────>│
    │                       │                       │
    │                       │     [data ready]      │
    │                       │<──────────────────────│
    │  handler(data)        │                       │
    │<─────────────────────│                       │
```

**Thread Pool Processing:**
- Multiple threads call `io_context.run()`
- Tasks automatically distributed to idle threads
- No manual thread synchronization needed

### Router Concurrency Control

```cpp
void Router::publish(const string& topic, const vector<uint8_t>& msg) {
    vector<shared_ptr<Session>> subscribers;
    
    {
        lock_guard<mutex> lock(mutex_);  // Hold lock briefly
        auto it = subscriptions_.find(topic);
        if (it != subscriptions_.end()) {
            subscribers.assign(it->second.begin(), it->second.end());
        }
    }  // Release lock
    
    // Send messages outside lock (avoid holding lock for long)
    for (auto& session : subscribers) {
        session->send(msg);
    }
}
```

**Advantages:**
- Small lock granularity
- Send operations don't block other operations
- Avoid deadlock

## Error Handling

### Network Errors

1. **Connection Disconnect**
   - Session destructor automatically calls `Router::unsubscribeAll()`
   - `shared_ptr` automatically manages lifecycle

2. **Read/Write Errors**
   ```cpp
   if (ec) {
       close();  // Close socket
       return;   // Session will eventually be destroyed
   }
   ```

3. **Oversized Messages**
   ```cpp
   if (length > MAX_MESSAGE_SIZE) {
       throw runtime_error("Message too large");
   }
   ```

### Protocol Errors

1. **JSON Parse Failure**
   - Catch exception, close connection
   - Log error

2. **Unknown Message Type**
   - Ignore and log
   - Don't close connection (fault tolerance)

## Performance Considerations

### Zero-Copy Optimization (Potential)

Current implementation:
```cpp
readBuffer_ (vector) → extractMessage() → new vector → handleMessage()
```

Can optimize to:
```cpp
readBuffer_ → string_view → handleMessage() (no copy)
```

### Memory Pool (Potential)

Current implementation allocates new vector each time, can use object pool:
```cpp
class BufferPool {
    queue<unique_ptr<vector<uint8_t>>> pool_;
    // Reuse buffers
};
```

### Batch Sending (Potential)

Currently sends each message individually, can change to:
```cpp
// Accumulate multiple messages
vector<uint8_t> batch;
for (auto& msg : pending) {
    batch.insert(batch.end(), msg.begin(), msg.end());
}
async_write(batch);  // Send all at once
```

## Scalability

### Horizontal Scaling

**Multi-Server Cluster:**
```
    Producer ──┐
    Producer ──┼──> Server 1 ──┐
    Producer ──┘                ├──> Load Balancer ──> Clients
                                │
    Producer ──> Server 2 ──────┘
```

**Need to Add:**
- Service discovery (etcd, Consul)
- Load balancing (HAProxy, Nginx)
- Inter-server communication (forward messages between servers)

### Vertical Scaling

- Increase thread count: `--threads N`
- Adjust message buffer size
- Use faster serialization (Protobuf)

### Persistence

**Add Storage Layer:**
```
Producer → Server → Router → Session → Client
                      ↓
                   Storage (SQLite/Redis)
```

## Monitoring Metrics

Recommended metrics to collect:
- Connection count
- Message throughput (msg/s)
- Message latency (p50, p95, p99)
- Subscription count
- Error rate
- CPU/memory usage

## Security Considerations

### Currently Unimplemented Security Features

1. **Authentication** - No client authentication
2. **Encryption** - Plaintext transmission
3. **Authorization** - No subscription permission control
4. **Rate Limiting** - No backpressure mechanism

### Security Features That Can Be Added

```cpp
// 1. TLS/SSL
boost::asio::ssl::stream<tcp::socket> ssl_socket;

// 2. Token Authentication
struct AuthMessage {
    string token;
};

// 3. Rate Limiting
class RateLimiter {
    int limit_;
    int current_;
    chrono::steady_clock::time_point last_reset_;
};
```

## Summary

This system implements a concise but fully functional distributed messaging system with:
- ✅ Clear architectural layering
- ✅ High-performance async I/O
- ✅ Type-safe protocol
- ✅ Good extensibility

Suitable as a learning project or foundation for small production systems.
