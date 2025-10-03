#pragma once

#include <boost/asio.hpp>
#include <memory>
#include <vector>
#include <queue>
#include <string>

namespace messaging {

class Router;

// Single client session
class Session : public std::enable_shared_from_this<Session> {
public:
    Session(boost::asio::ip::tcp::socket socket, std::shared_ptr<Router> router);
    ~Session();
    
    void start();
    void send(const std::vector<uint8_t>& message);
    void close();
    
    std::string getRemoteAddress() const;

private:
    void doRead();
    void doWrite();
    void handleMessage(const std::vector<uint8_t>& message);
    
    boost::asio::ip::tcp::socket socket_;
    std::shared_ptr<Router> router_;
    
    std::vector<uint8_t> readBuffer_;
    std::queue<std::vector<uint8_t>> writeQueue_;
    bool writing_ = false;
    
    std::string remoteAddress_;
};

} // namespace messaging

