#!/bin/bash

# Demo script - Automatically start server, producer, and client

set -e

BUILD_DIR="build"
BIN_DIR="${BUILD_DIR}/bin"

# Color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== Distributed Messaging System Demo ===${NC}"

# Check build
if [ ! -d "${BUILD_DIR}" ]; then
    echo -e "${YELLOW}Build directory does not exist, starting build...${NC}"
    cmake -S . -B ${BUILD_DIR} -DCMAKE_BUILD_TYPE=Release
    cmake --build ${BUILD_DIR} -j$(nproc)
fi

# Check executable files
if [ ! -f "${BIN_DIR}/server" ]; then
    echo -e "${RED}Error: Cannot find server executable${NC}"
    exit 1
fi

# Clean up previous processes
pkill -f "dist-messaging" 2>/dev/null || true
sleep 1

# Start server
echo -e "${GREEN}Starting server...${NC}"
${BIN_DIR}/server --port 5555 --threads 4 &
SERVER_PID=$!
sleep 2

# Start producers
echo -e "${GREEN}Starting producers (3 different sources)...${NC}"
${BIN_DIR}/producer --source cam_1 --rate 5 &
PRODUCER1_PID=$!

${BIN_DIR}/producer --source cam_2 --rate 3 &
PRODUCER2_PID=$!

${BIN_DIR}/producer --source cam_3 --rate 8 &
PRODUCER3_PID=$!

sleep 1

# Start client (if exists)
if [ -f "${BIN_DIR}/client-qt" ]; then
    echo -e "${GREEN}Starting Qt client...${NC}"
    ${BIN_DIR}/client-qt --host 127.0.0.1 --port 5555 &
    CLIENT_PID=$!
else
    echo -e "${YELLOW}Qt client not built${NC}"
    CLIENT_PID=""
fi

echo ""
echo -e "${GREEN}=== System Started ===${NC}"
echo "Server PID: $SERVER_PID"
echo "Producer PIDs: $PRODUCER1_PID, $PRODUCER2_PID, $PRODUCER3_PID"
[ -n "$CLIENT_PID" ] && echo "Client PID: $CLIENT_PID"
echo ""
echo -e "${YELLOW}Press Ctrl+C to stop all processes${NC}"

# Wait for interrupt signal
cleanup() {
    echo -e "\n${YELLOW}Stopping all processes...${NC}"
    kill $SERVER_PID $PRODUCER1_PID $PRODUCER2_PID $PRODUCER3_PID 2>/dev/null || true
    [ -n "$CLIENT_PID" ] && kill $CLIENT_PID 2>/dev/null || true
    echo -e "${GREEN}Stopped${NC}"
    exit 0
}

trap cleanup INT TERM

# Wait
wait
