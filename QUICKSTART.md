# Quick Start Guide

Get the complete distributed messaging system running in 5 minutes!

## Prerequisites

Make sure you have installed:
- C++17 compiler (GCC/Clang/MSVC)
- CMake >= 3.16
- Boost >= 1.70
- Qt6 (optional, for GUI client)

## Step 1: Clone and Build

### Linux / macOS

```bash
# 1. Navigate to project directory
cd dist-messaging

# 2. Build project
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x.x"
cmake --build build -j$(nproc)

# 3. Check build results
ls build/bin/
# Should see: server, producer, client-qt (if Qt is available), test_message
```

### Windows (PowerShell)

```powershell
# 1. Set Qt path (adjust according to your installation)
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.7.0\msvc2019_64"

# 2. Build project
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# 3. Check build results
dir build\bin\Release\
# Should see: server.exe, producer.exe, client-qt.exe, test_message.exe
```

## Step 2: Test Message Encoding/Decoding

First verify basic functionality:

```bash
# Linux/macOS
./build/bin/test_message

# Windows
.\build\bin\Release\test_message.exe
```

**Expected Output:**
```
=== Message Codec Test ===
Encoded message size: 174 bytes
Decoded message:
  Type: detection
  Timestamp: 1696000000
  Source: test_cam
  Objects: 2
    [0] person (conf: 0.95)
    [1] car (conf: 0.88)
Subscribe message size: 36 bytes
Ping message size: 18 bytes
Pong message size: 18 bytes
=== All tests passed ===
```

## Step 3: Run Complete System

### Method 1: Using Scripts (Recommended)

#### Linux / macOS
```bash
chmod +x scripts/run_demo.sh
./scripts/run_demo.sh
```

#### Windows
```cmd
scripts\run_demo.bat
```

The script will automatically start:
- 1 server
- 3 producers (different data sources)
- 1 Qt client (if available)

### Method 2: Manual Start (More Flexible)

**Terminal 1 - Start Server:**
```bash
./build/bin/server --port 5555 --threads 4
```

Success output:
```
=== Distributed Messaging Server ===
[Server] Listening on port 5555
[Server] Using 4 thread(s)
```

**Terminal 2 - Start Producer:**
```bash
./build/bin/producer --host 127.0.0.1 --port 5555 --source cam_1 --rate 10
```

Success output:
```
=== Detection Message Producer ===
[Producer] Connected to 127.0.0.1:5555
[Producer] Source: cam_1, Rate: 10 msg/s
```

**Terminal 3 - Start Qt Client:**
```bash
./build/bin/client-qt --host 127.0.0.1 --port 5555
```

A GUI window should appear and start displaying real-time detection results!

## Step 4: Verify Functionality

### In Qt Client

1. ✅ **Connection Status**: Top shows "Status: Connected" (green)
2. ✅ **Real-time Statistics**: See message count continuously increasing
3. ✅ **Data Table**: Table continuously shows new detection records

### In Server Terminal

You should see logs similar to:
```
[Session] Started: 127.0.0.1:xxxxx
[Router] Session subscribed to topic: detection (total: 1)
[Router] Publishing to 1 subscribers on topic: detection
```

### In Producer Terminal

You should see:
```
[Producer] Sent 10 messages
[Producer] Sent 20 messages
[Producer] Sent 30 messages
...
```

## Step 5: Extended Experiments

### Experiment 1: Add More Producers

Start more producers in new terminals:

```bash
# Terminal 4
./build/bin/producer --source cam_2 --rate 15

# Terminal 5
./build/bin/producer --source cam_3 --rate 5
```

**Observe**: Client statistics "Messages/sec" should increase to about 30 msg/s (10+15+5)

### Experiment 2: Start Multiple Clients

```bash
# Start clients in multiple new terminals
./build/bin/client-qt &
./build/bin/client-qt &
./build/bin/client-qt &
```

**Observe**:
- All clients should receive the same messages
- Server logs show subscriber count increasing

### Experiment 3: Test Disconnect and Reconnect

1. In client window click "Disconnect" button
2. Wait a few seconds
3. Click "Connect" button

**Observe**: Client resumes receiving messages

### Experiment 4: High Load Test

Start multiple high-rate producers:

```bash
for i in {1..5}; do
    ./build/bin/producer --source "stress_cam_$i" --rate 50 &
done
```

**Observe**:
- Client displays ~250 msg/s
- Check CPU usage: `top` (Linux/macOS) or Task Manager (Windows)

**Stop Test:**
```bash
pkill producer  # Linux/macOS
taskkill /f /im producer.exe  # Windows
```

## Common Issues

### ❌ Issue: Cannot find Boost library

```bash
# Linux
sudo apt install libboost-all-dev

# macOS
brew install boost

# Windows
# Download from https://www.boost.org/ and set BOOST_ROOT environment variable
```

### ❌ Issue: Cannot find Qt6

```bash
# Make sure CMAKE_PREFIX_PATH is set
export CMAKE_PREFIX_PATH="/path/to/Qt/6.x.x/gcc_64"  # Linux/macOS
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.x.x\msvc2019_64"   # Windows
```

Or build without Qt client (system still fully functional):
```bash
cmake -S . -B build  # Will automatically skip client if Qt6 is not available
```

### ❌ Issue: Port already in use

```
[Server] Exception: bind: Address already in use
```

**Solution**: Use a different port
```bash
./build/bin/server --port 5556
./build/bin/producer --port 5556
./build/bin/client-qt --port 5556
```

### ❌ Issue: Client connection failed

1. Confirm server is started: `ps aux | grep server`
2. Check firewall: `sudo ufw allow 5555` (Linux)
3. Test port: `telnet 127.0.0.1 5555`

### ❌ Issue: Not seeing messages

1. Confirm producer is connected (check server logs)
2. Confirm client has subscribed (client should receive ACK)
3. Check if producer is sending messages

## Command-Line Arguments Reference

### server
```
--port PORT       Listen port (default: 5555)
--threads N       I/O thread count (default: 4)
--help, -h        Show help
```

### producer
```
--host HOST       Server address (default: 127.0.0.1)
--port PORT       Server port (default: 5555)
--source ID       Data source identifier (default: cam_1)
--rate N          Message rate (msg/s) (default: 10)
--help, -h        Show help
```

### client-qt
```
--host, -H HOST   Server address (default: 127.0.0.1)
--port, -p PORT   Server port (default: 5555)
--help            Show help
```

## Performance Benchmarks

Reference performance on a typical laptop (Intel i7, 16GB RAM):

| Scenario | Producers | Consumers | Message Rate | CPU Usage | Memory Usage |
|----------|-----------|-----------|--------------|-----------|--------------|
| Basic | 1 | 1 | 10 msg/s | ~1% | ~20MB |
| Medium | 5 | 3 | 50 msg/s | ~5% | ~40MB |
| High Load | 10 | 5 | 200 msg/s | ~15% | ~80MB |
| Stress | 20 | 10 | 500 msg/s | ~30% | ~150MB |

## Next Steps

1. 📖 Read [README.md](README.md) for complete features
2. 🏗️ Check [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) to understand system design
3. 📝 Refer to [docs/USAGE_EXAMPLES.md](docs/USAGE_EXAMPLES.md) for more examples
4. 🔧 Modify the code and implement your own features!

## Get Help

- Check code comments
- Read all documentation in docs directory
- Review server and client log output

---

**Congratulations!** 🎉 You've successfully run a complete distributed messaging system!

Now you can:
- Modify message format
- Add new message types
- Implement data persistence
- Add web monitoring interface
- Deploy to production environment

**Happy Coding!** 💻
