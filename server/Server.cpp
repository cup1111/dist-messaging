#include "Server.h"
#include "Session.h"
#include "Router.h"
#include <iostream>

namespace messaging {

Server::Server(unsigned short port, size_t threadCount)
    : acceptor_(ioContext_, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)),
      router_(std::make_shared<Router>()) {
    
    std::cout << "[Server] Listening on port " << port << std::endl;
    std::cout << "[Server] Using " << threadCount << " thread(s)" << std::endl;
    
    // Pre-create threads
    for (size_t i = 0; i < threadCount - 1; ++i) {
        threads_.emplace_back([this]() {
            ioContext_.run();
        });
    }
}

Server::~Server() {
    stop();
}

void Server::run() {
    running_ = true;
    doAccept();
    ioContext_.run(); // Main thread also runs io_context
}

void Server::stop() {
    if (running_) {
        running_ = false;
        ioContext_.stop();
        
        for (auto& thread : threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }
        
        std::cout << "[Server] Stopped" << std::endl;
    }
}

void Server::doAccept() {
    acceptor_.async_accept(
        [this](boost::system::error_code ec, boost::asio::ip::tcp::socket socket) {
            if (!ec) {
                auto session = std::make_shared<Session>(std::move(socket), router_);
                session->start();
            } else {
                std::cerr << "[Server] Accept error: " << ec.message() << std::endl;
            }
            
            if (running_) {
                doAccept();
            }
        });
}

} // namespace messaging

