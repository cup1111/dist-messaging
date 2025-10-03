# Distributed Messaging System

A complete distributed Pub/Sub messaging system based on **C++ + Boost.Asio + Qt** for real-time processing and visualization of "detection result" messages.

## 📋 Project Overview

This project implements a complete message processing architecture:

- **Server**: High-performance asynchronous TCP server using Boost.Asio, manages client subscriptions and forwards messages
- **Producer**: Simulates detection devices, periodically generates and sends detection result messages
- **Qt Client**: Qt-based GUI application that subscribes to and visualizes detection data in real-time

### Core Features

✅ **Pub/Sub Pattern**: Supports multiple subscribers receiving messages simultaneously  
✅ **JSON Protocol**: Uses nlohmann/json library for message serialization  
✅ **Length-Prefix Protocol**: Reliable message transmission based on 4-byte length prefix  
✅ **Heartbeat Mechanism**: Automatic connection status detection  
✅ **Multi-threading Support**: Server supports multi-threaded I/O processing  
✅ **Real-time Statistics**: Qt client provides message statistics and visualization  

## 🏗️ System Architecture

```
┌──────────┐         ┌──────────┐         ┌──────────┐
│ Producer │────────>│  Server  │────────>│ Qt Client│
│(Simulator)│  TCP   │  (Hub)   │  TCP    │(Subscriber)│
└──────────┘         └──────────┘         └──────────┘
                           │
                           └────────────>┌──────────┐
                                  TCP    │ Client 2 │
                                         └──────────┘
```

### Directory Structure

```
dist-messaging/
├── common/                 # Common protocol and message modules
│   ├── Protocol.h          # Protocol constants definition
│   ├── Message.h           # Message structure definition
│   └── Message.cpp         # Message encoding/decoding implementation
├── server/                 # Server components
│   ├── main.cpp            # Server entry point
│   ├── Server.h/cpp        # TCP server
│   ├── Session.h/cpp       # Single connection session management
│   └── Router.h/cpp        # Message routing and subscription management
├── producer/               # Producer simulator
│   └── main.cpp
├── client-qt/              # Qt client
│   ├── main.cpp
│   ├── MainWindow.h/cpp    # Main window
│   └── ClientConnection.h/cpp  # Network connection management
├── CMakeLists.txt          # CMake build configuration
└── README.md               # This document
```

## 📦 Dependencies

### Required
- **C++17** or higher
- **CMake** >= 3.16
- **Boost** >= 1.70 (requires Boost.Asio and Boost.System)
- **nlohmann/json** >= 3.2.0 (automatically downloaded)

### Optional
- **Qt6** (Core, Widgets, Network) - for building Qt client

## 🔧 Build

### Windows (MSVC)

```powershell
# Set environment variables (adjust paths according to your installation)
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.x.x\msvc2019_64;C:\boost_1_xx_0"

# Build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### Linux / macOS

```bash
# Install dependencies
# Ubuntu/Debian
sudo apt install build-essential cmake libboost-all-dev qt6-base-dev

# macOS
brew install cmake boost qt@6

# Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x.x/gcc_64"
cmake --build build -j$(nproc)
```

### Build Artifacts

After successful compilation, executables are located in `build/bin/`:
- `server` - Message server
- `producer` - Message producer
- `client-qt` - Qt client (if Qt6 is available)

## 🚀 Run

### 1. Start Server

```bash
./build/bin/server --port 5555 --threads 4
```

**Parameters:**
- `--port`: Listen port (default: 5555)
- `--threads`: Number of I/O threads (default: 4)

### 2. Start Producer

```bash
./build/bin/producer --host 127.0.0.1 --port 5555 --rate 10 --source cam_1
```

**Parameters:**
- `--host`: Server address (default: 127.0.0.1)
- `--port`: Server port (default: 5555)
- `--rate`: Message send rate (messages per second, default: 10)
- `--source`: Data source identifier (default: cam_1)

You can start multiple producers to simulate different data sources:

```bash
# Terminal 1
./build/bin/producer --source cam_1 --rate 10

# Terminal 2
./build/bin/producer --source cam_2 --rate 5

# Terminal 3
./build/bin/producer --source cam_3 --rate 15
```

### 3. Start Qt Client

```bash
./build/bin/client-qt --host 127.0.0.1 --port 5555
```

**Parameters:**
- `--host, -H`: Server address (default: 127.0.0.1)
- `--port, -p`: Server port (default: 5555)

You can start multiple client instances to subscribe simultaneously.

## 📡 Message Protocol

### Transport Format

All messages use **4-byte length prefix + JSON content** format:

```
[4 bytes: message length (big-endian)][N bytes: JSON data]
```

### Message Types

#### 1. Detection Message

```json
{
  "type": "detection",
  "ts": 1690000000,
  "source": "cam_1",
  "objects": [
    {
      "label": "person",
      "conf": 0.92,
      "bbox": [100.5, 200.3, 50.2, 120.7]
    }
  ]
}
```

#### 2. Subscribe Message

```json
{
  "type": "subscribe",
  "topics": ["detection"]
}
```

#### 3. Heartbeat Messages (Ping/Pong)

```json
// Request
{"type": "ping"}

// Response
{"type": "pong"}
```

#### 4. Acknowledgment Message (ACK)

```json
{
  "type": "ack",
  "message": "subscribed"
}
```

## 🎨 Qt Client Interface

The Qt client provides rich visualization features:

### Main Features

1. **Connection Management**
   - Configurable server address and port
   - Real-time connection status display
   - Support for disconnect/reconnect

2. **Real-time Statistics**
   - Total message count
   - Messages per second
   - Total object count

3. **Data Table**
   - Displays all detection results
   - Includes timestamp, source, label, confidence, bounding box, etc.
   - Auto-limits display rows (max 1000 rows)
   - Supports sorting and selection

### Screenshot

```
┌─────────────────────────────────────────────────────────┐
│  Connection Settings                                     │
│  Host: [127.0.0.1] Port: [5555] [Connect] Status: Connected │
├─────────────────────────────────────────────────────────┤
│  Real-time Statistics                                    │
│  Total Messages: 245 | Messages/sec: 12 | Total Objects: 876 │
├─────────────────────────────────────────────────────────┤
│  Detection Results                                       │
│  Time              | Source| Label  | Confidence| Bbox    │
│  2025-10-02 10:30 | cam_1 | person | 0.92     | [100,200...│
│  2025-10-02 10:30 | cam_1 | car    | 0.87     | [350,150...│
│  ...                                                     │
└─────────────────────────────────────────────────────────┘
```

## 🧪 Test Scenarios

### Basic Functionality Test

```bash
# 1. Start server
./build/bin/server --port 5555

# 2. Start a producer (low rate)
./build/bin/producer --rate 2 --source test_cam

# 3. Start client, observe message reception
./build/bin/client-qt
```

### High Load Test

```bash
# Start multiple high-rate producers
for i in {1..10}; do
    ./build/bin/producer --source "cam_$i" --rate 50 &
done

# Start multiple clients to subscribe simultaneously
for i in {1..5}; do
    ./build/bin/client-qt &
done
```

### Network Test

```bash
# Run on different machines
# Machine A - Server
./build/bin/server --port 5555

# Machine B - Producer
./build/bin/producer --host <Machine_A_IP> --port 5555

# Machine C - Client
./build/bin/client-qt --host <Machine_A_IP> --port 5555
```

## 📊 Performance Characteristics

- **Multi-threaded I/O**: Server uses thread pool for concurrent connection handling
- **Asynchronous Communication**: Based on Boost.Asio non-blocking I/O
- **Message Buffering**: Automatic handling of partially received messages
- **Backpressure Handling**: Send queue prevents memory overflow
- **Connection Management**: Automatic cleanup of disconnected connections

## 🔜 Extension Features (Optional)

### 1. Configuration File Support

Create `config.json`:
```json
{
  "server": {
    "port": 5555,
    "threads": 4,
    "max_connections": 1000
  },
  "logging": {
    "level": "info",
    "file": "server.log"
  }
}
```

### 2. Logging System

Use spdlog library for structured logging:
```cpp
#include <spdlog/spdlog.h>

spdlog::info("[Server] Client connected: {}", address);
spdlog::warn("[Session] Slow consumer detected");
spdlog::error("[Router] Failed to publish message");
```

### 3. Protocol Buffers Version

Compare performance of JSON vs Protobuf:
- Serialization speed
- Message size
- CPU usage

### 4. Monitoring Dashboard

Add web interface to display:
- Connection count statistics
- Message throughput charts
- System resource usage

### 5. Persistence

Add message persistence:
- SQLite database
- Time-series database (InfluxDB)
- Message replay functionality

## 🐛 Troubleshooting

### Compilation Errors

**Issue**: `Cannot find Boost library`
```bash
# Solution: Set BOOST_ROOT environment variable
export BOOST_ROOT=/path/to/boost
# Or specify in CMake command
cmake -DBOOST_ROOT=/path/to/boost ...
```

**Issue**: `Cannot find Qt6`
```bash
# Solution: Set CMAKE_PREFIX_PATH
cmake -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64 ...
```

### Runtime Errors

**Issue**: `Port already in use`
```bash
# Check port usage
netstat -an | grep 5555  # Linux/macOS
netstat -an | findstr 5555  # Windows

# Use different port
./server --port 5556
```

**Issue**: `Connection refused`
- Confirm server is started
- Check firewall settings
- Verify IP address and port

## 📝 License

This project is for learning and demonstration purposes only.

## 👥 Contributing

Issues and Pull Requests are welcome!

## 📧 Contact

For questions or suggestions, please create a GitHub Issue.

---

**Happy Coding!** 🎉
