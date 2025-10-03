#include "Router.h"
#include "Session.h"
#include <iostream>

namespace messaging {

void Router::subscribe(const std::string& topic, std::shared_ptr<Session> session) {
    std::lock_guard<std::mutex> lock(mutex_);
    subscriptions_[topic].insert(session);
    std::cout << "[Router] Session subscribed to topic: " << topic 
              << " (total: " << subscriptions_[topic].size() << ")" << std::endl;
}

void Router::unsubscribe(const std::string& topic, std::shared_ptr<Session> session) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = subscriptions_.find(topic);
    if (it != subscriptions_.end()) {
        it->second.erase(session);
        if (it->second.empty()) {
            subscriptions_.erase(it);
        }
    }
}

void Router::unsubscribeAll(std::shared_ptr<Session> session) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [topic, sessions] : subscriptions_) {
        sessions.erase(session);
    }
    
    // Remove empty topics
    for (auto it = subscriptions_.begin(); it != subscriptions_.end();) {
        if (it->second.empty()) {
            it = subscriptions_.erase(it);
        } else {
            ++it;
        }
    }
}

void Router::publish(const std::string& topic, const std::vector<uint8_t>& message) {
    std::vector<std::shared_ptr<Session>> subscribers;
    
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = subscriptions_.find(topic);
        if (it != subscriptions_.end()) {
            subscribers.assign(it->second.begin(), it->second.end());
        }
    }
    
    std::cout << "[Router] Publishing to " << subscribers.size() 
              << " subscribers on topic: " << topic << std::endl;
    
    for (auto& session : subscribers) {
        session->send(message);
    }
}

size_t Router::getSubscriberCount(const std::string& topic) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = subscriptions_.find(topic);
    return (it != subscriptions_.end()) ? it->second.size() : 0;
}

std::vector<std::string> Router::getTopics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> topics;
    for (const auto& [topic, _] : subscriptions_) {
        topics.push_back(topic);
    }
    return topics;
}

} // namespace messaging

