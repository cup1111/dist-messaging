#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <nlohmann/json.hpp>

namespace messaging {

using json = nlohmann::json;

// Detection object
struct DetectionObject {
    std::string label;
    double confidence;
    std::vector<double> bbox; // [x, y, w, h]

    json toJson() const;
    static DetectionObject fromJson(const json& j);
};

// Detection message
struct DetectionMessage {
    std::string type = "detection";
    int64_t timestamp;
    std::string source;
    std::vector<DetectionObject> objects;

    json toJson() const;
    static DetectionMessage fromJson(const json& j);
};

// Subscribe message
struct SubscribeMessage {
    std::string type = "subscribe";
    std::vector<std::string> topics;

    json toJson() const;
    static SubscribeMessage fromJson(const json& j);
};

// Heartbeat messages
struct PingMessage {
    std::string type = "ping";
    json toJson() const;
};

struct PongMessage {
    std::string type = "pong";
    json toJson() const;
};

// Message codec utilities
class MessageCodec {
public:
    // Encode message to byte stream with length prefix
    static std::vector<uint8_t> encode(const json& msg);
    
    // Decode JSON string
    static json decode(const std::string& data);
    
    // Extract message from byte stream with length prefix
    // Returns empty vector if data is incomplete
    static std::vector<uint8_t> extractMessage(const std::vector<uint8_t>& buffer, size_t& bytesConsumed);

    // Convenience functions
    static std::vector<uint8_t> encodeDetection(
        const std::string& source,
        int64_t timestamp,
        const std::vector<DetectionObject>& objects);
    
    static std::vector<uint8_t> encodeSubscribe(const std::vector<std::string>& topics);
    static std::vector<uint8_t> encodePing();
    static std::vector<uint8_t> encodePong();
};

} // namespace messaging

