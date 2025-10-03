#pragma once

#include <boost/asio.hpp>
#include <memory>
#include <vector>
#include <thread>

namespace messaging {

class Router;

// TCP Server
class Server {
public:
    Server(unsigned short port, size_t threadCount = 1);
    ~Server();
    
    void run();
    void stop();

private:
    void doAccept();
    
    boost::asio::io_context ioContext_;
    boost::asio::ip::tcp::acceptor acceptor_;
    std::shared_ptr<Router> router_;
    std::vector<std::thread> threads_;
    bool running_ = false;
};

} // namespace messaging

