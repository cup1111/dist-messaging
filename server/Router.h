#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <mutex>
#include <vector>

namespace messaging {

class Session; // Forward declaration

// Message router - manages subscriptions and message distribution
class Router {
public:
    Router() = default;
    
    // Subscribe to a topic
    void subscribe(const std::string& topic, std::shared_ptr<Session> session);
    
    // Unsubscribe from a topic
    void unsubscribe(const std::string& topic, std::shared_ptr<Session> session);
    
    // Unsubscribe from all topics (called when session closes)
    void unsubscribeAll(std::shared_ptr<Session> session);
    
    // Publish message to a topic
    void publish(const std::string& topic, const std::vector<uint8_t>& message);
    
    // Get subscriber count for a topic
    size_t getSubscriberCount(const std::string& topic) const;
    
    // Get all topics
    std::vector<std::string> getTopics() const;

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::unordered_set<std::shared_ptr<Session>>> subscriptions_;
};

} // namespace messaging

