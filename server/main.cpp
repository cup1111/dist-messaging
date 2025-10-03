#include "Server.h"
#include <iostream>
#include <csignal>
#include <memory>

std::unique_ptr<messaging::Server> g_server;

void signalHandler(int signal) {
    std::cout << "\n[Main] Received signal " << signal << ", shutting down..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
}

int main(int argc, char* argv[]) {
    unsigned short port = 5555;
    size_t threads = 4;
    
    // Simple command-line argument parsing
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = static_cast<unsigned short>(std::atoi(argv[++i]));
        } else if (arg == "--threads" && i + 1 < argc) {
            threads = std::atoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [OPTIONS]\n"
                      << "Options:\n"
                      << "  --port PORT       Server port (default: 5555)\n"
                      << "  --threads N       Number of threads (default: 4)\n"
                      << "  --help, -h        Show this help\n";
            return 0;
        }
    }
    
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    try {
        std::cout << "=== Distributed Messaging Server ===" << std::endl;
        g_server = std::make_unique<messaging::Server>(port, threads);
        g_server->run();
    } catch (const std::exception& e) {
        std::cerr << "[Main] Exception: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

