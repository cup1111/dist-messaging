#!/bin/bash
# Project integrity verification script

set -e

echo "=========================================="
echo "  Distributed Messaging System - Project Verification"
echo "=========================================="
echo ""

# Color definitions
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

success() {
    echo -e "${GREEN}✓${NC} $1"
}

fail() {
    echo -e "${RED}✗${NC} $1"
}

info() {
    echo -e "${YELLOW}➜${NC} $1"
}

# Check project structure
echo "1. Checking project structure..."

required_files=(
    "CMakeLists.txt"
    "README.md"
    "QUICKSTART.md"
    "PROJECT_SUMMARY.md"
    "LICENSE"
    "CONTRIBUTING.md"
    ".gitignore"
)

for file in "${required_files[@]}"; do
    if [ -f "$file" ]; then
        success "$file exists"
    else
        fail "$file missing"
        exit 1
    fi
done

required_dirs=(
    "common"
    "server"
    "producer"
    "client-qt"
    "docs"
    "examples"
    "scripts"
)

for dir in "${required_dirs[@]}"; do
    if [ -d "$dir" ]; then
        success "$dir/ directory exists"
    else
        fail "$dir/ directory missing"
        exit 1
    fi
done

echo ""

# Check source files
echo "2. Checking source files..."

source_files=(
    "common/Protocol.h"
    "common/Message.h"
    "common/Message.cpp"
    "server/Server.h"
    "server/Server.cpp"
    "server/Session.h"
    "server/Session.cpp"
    "server/Router.h"
    "server/Router.cpp"
    "server/main.cpp"
    "producer/main.cpp"
    "client-qt/ClientConnection.h"
    "client-qt/ClientConnection.cpp"
    "client-qt/MainWindow.h"
    "client-qt/MainWindow.cpp"
    "client-qt/main.cpp"
    "examples/test_message.cpp"
)

for file in "${source_files[@]}"; do
    if [ -f "$file" ]; then
        success "$file"
    else
        fail "$file missing"
        exit 1
    fi
done

echo ""

# Check documentation
echo "3. Checking documentation..."

doc_files=(
    "docs/ARCHITECTURE.md"
    "docs/USAGE_EXAMPLES.md"
)

for file in "${doc_files[@]}"; do
    if [ -f "$file" ]; then
        success "$file"
    else
        fail "$file missing"
        exit 1
    fi
done

echo ""

# Code statistics
echo "4. Code statistics..."

if command -v cloc &> /dev/null; then
    cloc --quiet common/ server/ producer/ client-qt/ examples/
else
    info "cloc not installed, skipping code statistics"
    
    # Simple statistics
    cpp_count=$(find . -name "*.cpp" | wc -l)
    h_count=$(find . -name "*.h" | wc -l)
    echo "   C++ source files: $cpp_count"
    echo "   Header files: $h_count"
fi

echo ""

# Try to build
echo "5. Attempting CMake configuration..."

if [ -d "build" ]; then
    info "Cleaning old build directory..."
    rm -rf build
fi

mkdir -p build

if cmake -S . -B build -DCMAKE_BUILD_TYPE=Release > build/cmake_output.log 2>&1; then
    success "CMake configuration successful"
    
    echo ""
    echo "6. Attempting to build project..."
    
    if cmake --build build -j$(nproc) > build/build_output.log 2>&1; then
        success "Project build successful"
        
        echo ""
        echo "7. Checking executable files..."
        
        if [ -f "build/bin/server" ]; then
            success "server executable generated"
        else
            fail "server executable not generated"
        fi
        
        if [ -f "build/bin/producer" ]; then
            success "producer executable generated"
        else
            fail "producer executable not generated"
        fi
        
        if [ -f "build/bin/test_message" ]; then
            success "test_message executable generated"
        else
            fail "test_message executable not generated"
        fi
        
        if [ -f "build/bin/client-qt" ]; then
            success "client-qt executable generated"
        else
            info "client-qt not built (Qt6 may not be installed)"
        fi
        
        echo ""
        echo "8. Running test program..."
        
        if ./build/bin/test_message > build/test_output.log 2>&1; then
            success "Test program ran successfully"
            echo ""
            cat build/test_output.log
        else
            fail "Test program failed"
            cat build/test_output.log
        fi
        
    else
        fail "Project build failed"
        tail -n 20 build/build_output.log
        exit 1
    fi
    
else
    fail "CMake configuration failed"
    cat build/cmake_output.log
    exit 1
fi

echo ""
echo "=========================================="
echo -e "${GREEN}✓ Project verification complete!${NC}"
echo "=========================================="
echo ""
echo "Project statistics:"
echo "  - Source files: $(find . -name "*.cpp" -o -name "*.h" | wc -l) files"
echo "  - Documentation: $(find . -name "*.md" | wc -l) files"
echo "  - Executables: $(find build/bin -type f 2>/dev/null | wc -l) files"
echo ""
echo "Next steps:"
echo "  1. Run demo: ./scripts/run_demo.sh"
echo "  2. Read documentation: cat README.md"
echo "  3. View quick start: cat QUICKSTART.md"
echo ""
