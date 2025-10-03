#include "Session.h"
#include "Router.h"
#include "../common/Message.h"
#include "../common/Protocol.h"
#include <iostream>

namespace messaging {

Session::Session(boost::asio::ip::tcp::socket socket, std::shared_ptr<Router> router)
    : socket_(std::move(socket)), router_(router) {
    try {
        remoteAddress_ = socket_.remote_endpoint().address().to_string() + ":" +
                        std::to_string(socket_.remote_endpoint().port());
    } catch (...) {
        remoteAddress_ = "unknown";
    }
}

Session::~Session() {
    std::cout << "[Session] Destroyed: " << remoteAddress_ << std::endl;
    router_->unsubscribeAll(shared_from_this());
}

void Session::start() {
    std::cout << "[Session] Started: " << remoteAddress_ << std::endl;
    doRead();
}

void Session::send(const std::vector<uint8_t>& message) {
    auto self = shared_from_this();
    boost::asio::post(socket_.get_executor(), [this, self, message]() {
        writeQueue_.push(message);
        if (!writing_) {
            doWrite();
        }
    });
}

void Session::close() {
    boost::system::error_code ec;
    socket_.close(ec);
}

std::string Session::getRemoteAddress() const {
    return remoteAddress_;
}

void Session::doRead() {
    auto self = shared_from_this();
    
    // Create temporary buffer
    auto buffer = std::make_shared<std::vector<uint8_t>>(8192);
    
    socket_.async_read_some(
        boost::asio::buffer(*buffer),
        [this, self, buffer](boost::system::error_code ec, std::size_t length) {
            if (!ec) {
                // Append data to buffer
                readBuffer_.insert(readBuffer_.end(), buffer->begin(), buffer->begin() + length);
                
                // Try to extract messages
                while (!readBuffer_.empty()) {
                    size_t bytesConsumed = 0;
                    try {
                        auto message = MessageCodec::extractMessage(readBuffer_, bytesConsumed);
                        if (message.empty()) {
                            break; // Incomplete data, wait for more
                        }
                        
                        // Remove processed data from buffer
                        readBuffer_.erase(readBuffer_.begin(), readBuffer_.begin() + bytesConsumed);
                        
                        // Handle message
                        handleMessage(message);
                    } catch (const std::exception& e) {
                        std::cerr << "[Session] Error extracting message: " << e.what() << std::endl;
                        close();
                        return;
                    }
                }
                
                doRead();
            } else if (ec != boost::asio::error::operation_aborted) {
                std::cout << "[Session] Connection closed: " << remoteAddress_ 
                         << " (" << ec.message() << ")" << std::endl;
                close();
            }
        });
}

void Session::doWrite() {
    if (writeQueue_.empty()) {
        writing_ = false;
        return;
    }
    
    writing_ = true;
    auto self = shared_from_this();
    const auto& message = writeQueue_.front();
    
    boost::asio::async_write(
        socket_,
        boost::asio::buffer(message),
        [this, self](boost::system::error_code ec, std::size_t /*length*/) {
            if (!ec) {
                writeQueue_.pop();
                doWrite();
            } else {
                std::cerr << "[Session] Write error: " << ec.message() << std::endl;
                close();
            }
        });
}

void Session::handleMessage(const std::vector<uint8_t>& message) {
    try {
        std::string json_str(message.begin(), message.end());
        auto j = MessageCodec::decode(json_str);
        
        std::string type = j.at("type").get<std::string>();
        
        if (type == MSG_TYPE_SUBSCRIBE) {
            auto topics = j.at("topics").get<std::vector<std::string>>();
            for (const auto& topic : topics) {
                router_->subscribe(topic, shared_from_this());
            }
            
            // Send acknowledgment
            auto ack = json{{"type", MSG_TYPE_ACK}, {"message", "subscribed"}};
            send(MessageCodec::encode(ack));
            
        } else if (type == MSG_TYPE_UNSUBSCRIBE) {
            auto topics = j.at("topics").get<std::vector<std::string>>();
            for (const auto& topic : topics) {
                router_->unsubscribe(topic, shared_from_this());
            }
            
        } else if (type == MSG_TYPE_PING) {
            send(MessageCodec::encodePong());
            
        } else if (type == MSG_TYPE_DETECTION) {
            // Forward detection message from producer to subscribers
            router_->publish(TOPIC_DETECTION, MessageCodec::encode(j));
            
        } else {
            std::cout << "[Session] Unknown message type: " << type << std::endl;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[Session] Error handling message: " << e.what() << std::endl;
    }
}

} // namespace messaging

