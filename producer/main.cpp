#include "../common/Message.h"
#include "../common/Protocol.h"
#include <boost/asio.hpp>
#include <iostream>
#include <random>
#include <thread>
#include <chrono>
#include <csignal>

using namespace messaging;
namespace asio = boost::asio;

bool g_running = true;

void signalHandler(int signal) {
    std::cout << "\n[Producer] Received signal " << signal << ", stopping..." << std::endl;
    g_running = false;
}

class Producer {
public:
    Producer(const std::string& host, unsigned short port, 
             const std::string& source, int rate)
        : host_(host), port_(port), source_(source), rate_(rate),
          socket_(ioContext_) {
        
        std::random_device rd;
        rng_.seed(rd());
    }
    
    void run() {
        try {
            connect();
            
            std::cout << "[Producer] Connected to " << host_ << ":" << port_ << std::endl;
            std::cout << "[Producer] Source: " << source_ << ", Rate: " << rate_ << " msg/s" << std::endl;
            
            auto interval = std::chrono::milliseconds(1000 / rate_);
            
            while (g_running) {
                auto start = std::chrono::steady_clock::now();
                
                sendDetectionMessage();
                
                auto elapsed = std::chrono::steady_clock::now() - start;
                auto sleep_time = interval - elapsed;
                
                if (sleep_time > std::chrono::milliseconds(0)) {
                    std::this_thread::sleep_for(sleep_time);
                }
            }
            
        } catch (const std::exception& e) {
            std::cerr << "[Producer] Error: " << e.what() << std::endl;
        }
    }

private:
    void connect() {
        asio::ip::tcp::resolver resolver(ioContext_);
        auto endpoints = resolver.resolve(host_, std::to_string(port_));
        asio::connect(socket_, endpoints);
    }
    
    void sendDetectionMessage() {
        // Generate random detection results
        int numObjects = std::uniform_int_distribution<>(1, 5)(rng_);
        std::vector<DetectionObject> objects;
        
        static const std::vector<std::string> labels = {
            "person", "car", "bicycle", "dog", "cat", "truck", "bus"
        };
        
        for (int i = 0; i < numObjects; ++i) {
            DetectionObject obj;
            obj.label = labels[std::uniform_int_distribution<>(0, labels.size() - 1)(rng_)];
            obj.confidence = std::uniform_real_distribution<>(0.7, 0.99)(rng_);
            
            // Random bounding box [x, y, w, h]
            obj.bbox = {
                std::uniform_real_distribution<>(0.0, 800.0)(rng_),
                std::uniform_real_distribution<>(0.0, 600.0)(rng_),
                std::uniform_real_distribution<>(50.0, 200.0)(rng_),
                std::uniform_real_distribution<>(50.0, 200.0)(rng_)
            };
            
            objects.push_back(obj);
        }
        
        // Get current timestamp
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()).count();
        
        // Encode and send
        auto message = MessageCodec::encodeDetection(source_, timestamp, objects);
        
        boost::system::error_code ec;
        asio::write(socket_, asio::buffer(message), ec);
        
        if (ec) {
            std::cerr << "[Producer] Send error: " << ec.message() << std::endl;
            g_running = false;
        } else {
            static int count = 0;
            if (++count % 10 == 0) {
                std::cout << "[Producer] Sent " << count << " messages" << std::endl;
            }
        }
    }
    
    std::string host_;
    unsigned short port_;
    std::string source_;
    int rate_;
    
    asio::io_context ioContext_;
    asio::ip::tcp::socket socket_;
    std::mt19937 rng_;
};

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    unsigned short port = 5555;
    std::string source = "cam_1";
    int rate = 10;
    
    // Command-line argument parsing
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = static_cast<unsigned short>(std::atoi(argv[++i]));
        } else if (arg == "--source" && i + 1 < argc) {
            source = argv[++i];
        } else if (arg == "--rate" && i + 1 < argc) {
            rate = std::atoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [OPTIONS]\n"
                      << "Options:\n"
                      << "  --host HOST       Server host (default: 127.0.0.1)\n"
                      << "  --port PORT       Server port (default: 5555)\n"
                      << "  --source ID       Source identifier (default: cam_1)\n"
                      << "  --rate N          Messages per second (default: 10)\n"
                      << "  --help, -h        Show this help\n";
            return 0;
        }
    }
    
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    std::cout << "=== Detection Message Producer ===" << std::endl;
    
    Producer producer(host, port, source, rate);
    producer.run();
    
    std::cout << "[Producer] Exited" << std::endl;
    return 0;
}

