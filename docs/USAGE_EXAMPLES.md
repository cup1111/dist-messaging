# Usage Examples

This document provides examples for various practical usage scenarios.

## Basic Usage

### Scenario 1: Single Producer + Single Consumer

The simplest configuration, suitable for testing and learning.

```bash
# Terminal 1: Start server
./build/bin/server --port 5555

# Terminal 2: Start producer
./build/bin/producer --host 127.0.0.1 --port 5555 --source camera_1 --rate 5

# Terminal 3: Start client
./build/bin/client-qt --host 127.0.0.1 --port 5555
```

**Expected Results:**
- Server displays connection logs
- Producer sends 5 messages per second
- Client displays detection results in real-time

---

## Advanced Scenarios

### Scenario 2: Multiple Producers Simulating Real Environment

Simulate multiple cameras/sensors working simultaneously.

```bash
# Start server
./build/bin/server --port 5555 --threads 8

# Simulate 3 cameras with different rates
./build/bin/producer --source front_camera --rate 30 &
./build/bin/producer --source back_camera --rate 20 &
./build/bin/producer --source side_camera --rate 15 &

# Start client
./build/bin/client-qt
```

**Configuration:**
- `front_camera`: 30 fps (main camera)
- `back_camera`: 20 fps (rear camera)
- `side_camera`: 15 fps (side camera)

**Observe:**
- Client will see mixed messages from different sources
- Statistics panel shows total rate of ~65 msg/s

---

### Scenario 3: Multiple Clients Subscribing Simultaneously

Test message broadcasting functionality.

```bash
# Start server
./build/bin/server --port 5555

# Start 1 producer
./build/bin/producer --source test_cam --rate 10 &

# Start 3 clients
./build/bin/client-qt --host 127.0.0.1 --port 5555 &
./build/bin/client-qt --host 127.0.0.1 --port 5555 &
./build/bin/client-qt --host 127.0.0.1 --port 5555 &
```

**Verify:**
- All clients should receive the same messages
- Check timestamps to confirm they're the same message

---

### Scenario 4: Stress Test

Test system performance limits.

```bash
# Start server (more threads)
./build/bin/server --port 5555 --threads 16

# Start 10 high-rate producers
for i in {1..10}; do
    ./build/bin/producer --source "stress_cam_$i" --rate 100 &
done

# Start multiple clients to receive
for i in {1..5}; do
    ./build/bin/client-qt &
done
```

**Monitoring Metrics:**
- Total throughput: ~1000 msg/s
- CPU usage
- Memory usage
- Message latency

**Stop Stress Test:**
```bash
# Linux/macOS
pkill -f producer
pkill -f client-qt

# Windows
taskkill /f /im producer.exe
taskkill /f /im client-qt.exe
```

---

### Scenario 5: Cross-Machine Deployment

Simulate real distributed environment.

**Machine A (Server): 192.168.1.100**
```bash
./build/bin/server --port 5555 --threads 8
```

**Machine B (Producer): 192.168.1.101**
```bash
./build/bin/producer --host 192.168.1.100 --port 5555 --source machine_b_cam --rate 20
```

**Machine C (Producer): 192.168.1.102**
```bash
./build/bin/producer --host 192.168.1.100 --port 5555 --source machine_c_cam --rate 25
```

**Machine D (Client): 192.168.1.103**
```bash
./build/bin/client-qt --host 192.168.1.100 --port 5555
```

**Notes:**
- Ensure firewall allows port 5555
- Check network latency: `ping 192.168.1.100`

---

## Fault Scenario Testing

### Scenario 6: Producer Disconnect and Reconnect

Test system robustness.

```bash
# Start server and client
./build/bin/server --port 5555 &
./build/bin/client-qt &

# Start producer
./build/bin/producer --source test_cam --rate 5 &
PRODUCER_PID=$!

# Wait 5 seconds
sleep 5

# Kill producer
kill $PRODUCER_PID

# Wait 3 seconds
sleep 3

# Restart producer
./build/bin/producer --source test_cam --rate 5 &
```

**Observe:**
- Server logs show connection close and new connection
- Client continues receiving messages after producer restarts

---

### Scenario 7: Client Disconnect and Reconnect

Test subscription management.

```bash
# Start server and producer
./build/bin/server --port 5555 &
./build/bin/producer --source test_cam --rate 5 &

# Start client
./build/bin/client-qt &
CLIENT_PID=$!

# Wait 5 seconds
sleep 5

# Kill client
kill $CLIENT_PID

# Server logs should show subscriptions cleaned up
# Wait 3 seconds then restart client
sleep 3
./build/bin/client-qt &
```

**Verify:**
- Server correctly cleans up disconnected subscriptions
- Client auto-resubscribes after reconnection

---

## Debugging Techniques

### Use Log Redirection

```bash
# Save server logs to file
./build/bin/server --port 5555 > server.log 2>&1 &

# View logs in real-time
tail -f server.log

# Search for specific messages
grep "detection" server.log
```

### Use Network Tools for Monitoring

```bash
# View connection status
netstat -an | grep 5555

# View real-time connection count
watch -n 1 "netstat -an | grep 5555 | wc -l"

# Use tcpdump to capture packets
sudo tcpdump -i lo port 5555 -w capture.pcap
```

### Performance Analysis

```bash
# Linux - use perf
perf record ./build/bin/server --port 5555
# ... run for a while then Ctrl+C
perf report

# View CPU usage
top -p $(pgrep server)

# View memory usage
pmap $(pgrep server)
```

---

## Custom Extensions

### Add Auto-Reconnect (Client)

In `ClientConnection.cpp` add:

```cpp
void ClientConnection::onDisconnected() {
    qDebug() << "[Client] Disconnected";
    pingTimer_->stop();
    emit disconnected();
    
    // Add auto-reconnect
    QTimer::singleShot(5000, this, [this]() {
        if (!isConnected()) {
            qDebug() << "[Client] Attempting reconnect...";
            connectToServer(lastHost_, lastPort_);
        }
    });
}
```

### Add Message Filtering (Client)

In `MainWindow` add filtering functionality:

```cpp
// Add member variables
QComboBox* sourceFilter_;
QLineEdit* labelFilter_;

// Filter in onDetectionReceived
void MainWindow::onDetectionReceived(const DetectionMessage& msg) {
    // Filter by source
    QString selectedSource = sourceFilter_->currentText();
    if (selectedSource != "All" && 
        msg.source != selectedSource.toStdString()) {
        return;
    }
    
    // Filter by label
    QString filterText = labelFilter_->text().toLower();
    if (!filterText.isEmpty()) {
        bool found = false;
        for (const auto& obj : msg.objects) {
            if (QString::fromStdString(obj.label).toLower().contains(filterText)) {
                found = true;
                break;
            }
        }
        if (!found) return;
    }
    
    addDetectionToTable(msg);
    // ...
}
```

---

## Production Environment Recommendations

### Configuration File

Create `config.json`:

```json
{
  "server": {
    "host": "0.0.0.0",
    "port": 5555,
    "threads": 8,
    "max_connections": 1000,
    "buffer_size": 8192
  },
  "logging": {
    "level": "info",
    "file": "/var/log/messaging/server.log",
    "max_size": "100MB",
    "max_files": 10
  }
}
```

### Use systemd for Management (Linux)

Create `/etc/systemd/system/messaging-server.service`:

```ini
[Unit]
Description=Distributed Messaging Server
After=network.target

[Service]
Type=simple
User=messaging
WorkingDirectory=/opt/messaging
ExecStart=/opt/messaging/bin/server --port 5555 --threads 8
Restart=always
RestartSec=10

[Install]
WantedBy=multi-user.target
```

Start service:
```bash
sudo systemctl enable messaging-server
sudo systemctl start messaging-server
sudo systemctl status messaging-server
```

### Docker Deployment

Create `Dockerfile`:

```dockerfile
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    build-essential cmake libboost-all-dev \
    && rm -rf /var/lib/apt/lists/*

COPY . /app
WORKDIR /app
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build -j$(nproc)

EXPOSE 5555
CMD ["./build/bin/server", "--port", "5555"]
```

Build and run:
```bash
docker build -t messaging-server .
docker run -d -p 5555:5555 --name server messaging-server
```

---

## Troubleshooting Checklist

| Issue | Possible Cause | Solution |
|-------|---------------|----------|
| Connection refused | Server not started | Check `ps aux \| grep server` |
| Port in use | Another program using port | Use different port or close occupying program |
| Messages not received | Not subscribed to topic | Check if subscribe message was sent |
| High latency | Network issues/high load | Check network/increase thread count |
| Memory leak | Session not cleaned up | Check `shared_ptr` circular references |
| CPU 100% | Infinite loop/busy wait | Use profiler to locate |

---

## Next Steps

- Add more message types (status, config, etc.)
- Implement message priority
- Add QoS (Quality of Service)
- Implement message persistence and replay
- Add web monitoring interface
