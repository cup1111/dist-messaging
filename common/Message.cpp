#include "Message.h"
#include "Protocol.h"
#include <chrono>
#include <cstring>
#include <stdexcept>

namespace messaging {

// DetectionObject implementation
json DetectionObject::toJson() const {
    return json{
        {"label", label},
        {"conf", confidence},
        {"bbox", bbox}
    };
}

DetectionObject DetectionObject::fromJson(const json& j) {
    DetectionObject obj;
    obj.label = j.at("label").get<std::string>();
    obj.confidence = j.at("conf").get<double>();
    obj.bbox = j.at("bbox").get<std::vector<double>>();
    return obj;
}

// DetectionMessage implementation
json DetectionMessage::toJson() const {
    json objects_json = json::array();
    for (const auto& obj : objects) {
        objects_json.push_back(obj.toJson());
    }
    
    return json{
        {"type", type},
        {"ts", timestamp},
        {"source", source},
        {"objects", objects_json}
    };
}

DetectionMessage DetectionMessage::fromJson(const json& j) {
    DetectionMessage msg;
    msg.type = j.at("type").get<std::string>();
    msg.timestamp = j.at("ts").get<int64_t>();
    msg.source = j.at("source").get<std::string>();
    
    for (const auto& obj_json : j.at("objects")) {
        msg.objects.push_back(DetectionObject::fromJson(obj_json));
    }
    
    return msg;
}

// SubscribeMessage implementation
json SubscribeMessage::toJson() const {
    return json{
        {"type", type},
        {"topics", topics}
    };
}

SubscribeMessage SubscribeMessage::fromJson(const json& j) {
    SubscribeMessage msg;
    msg.type = j.at("type").get<std::string>();
    msg.topics = j.at("topics").get<std::vector<std::string>>();
    return msg;
}

// PingMessage implementation
json PingMessage::toJson() const {
    return json{{"type", type}};
}

// PongMessage implementation
json PongMessage::toJson() const {
    return json{{"type", type}};
}

// MessageCodec implementation
std::vector<uint8_t> MessageCodec::encode(const json& msg) {
    std::string json_str = msg.dump();
    uint32_t length = static_cast<uint32_t>(json_str.size());
    
    if (length > MAX_MESSAGE_SIZE) {
        throw std::runtime_error("Message too large");
    }
    
    std::vector<uint8_t> result(LENGTH_PREFIX_SIZE + length);
    
    // Network byte order (big-endian)
    result[0] = (length >> 24) & 0xFF;
    result[1] = (length >> 16) & 0xFF;
    result[2] = (length >> 8) & 0xFF;
    result[3] = length & 0xFF;
    
    std::memcpy(result.data() + LENGTH_PREFIX_SIZE, json_str.data(), length);
    
    return result;
}

json MessageCodec::decode(const std::string& data) {
    return json::parse(data);
}

std::vector<uint8_t> MessageCodec::extractMessage(const std::vector<uint8_t>& buffer, size_t& bytesConsumed) {
    bytesConsumed = 0;
    
    if (buffer.size() < LENGTH_PREFIX_SIZE) {
        return {}; // Incomplete data
    }
    
    // Parse length (big-endian)
    uint32_t length = (static_cast<uint32_t>(buffer[0]) << 24) |
                      (static_cast<uint32_t>(buffer[1]) << 16) |
                      (static_cast<uint32_t>(buffer[2]) << 8) |
                      static_cast<uint32_t>(buffer[3]);
    
    if (length > MAX_MESSAGE_SIZE) {
        throw std::runtime_error("Message length exceeds maximum");
    }
    
    if (buffer.size() < LENGTH_PREFIX_SIZE + length) {
        return {}; // Incomplete data
    }
    
    bytesConsumed = LENGTH_PREFIX_SIZE + length;
    
    std::vector<uint8_t> message(buffer.begin() + LENGTH_PREFIX_SIZE,
                                  buffer.begin() + bytesConsumed);
    
    return message;
}

std::vector<uint8_t> MessageCodec::encodeDetection(
    const std::string& source,
    int64_t timestamp,
    const std::vector<DetectionObject>& objects) {
    
    DetectionMessage msg;
    msg.source = source;
    msg.timestamp = timestamp;
    msg.objects = objects;
    
    return encode(msg.toJson());
}

std::vector<uint8_t> MessageCodec::encodeSubscribe(const std::vector<std::string>& topics) {
    SubscribeMessage msg;
    msg.topics = topics;
    return encode(msg.toJson());
}

std::vector<uint8_t> MessageCodec::encodePing() {
    PingMessage msg;
    return encode(msg.toJson());
}

std::vector<uint8_t> MessageCodec::encodePong() {
    PongMessage msg;
    return encode(msg.toJson());
}

} // namespace messaging

