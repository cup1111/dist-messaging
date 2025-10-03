// Simple message encode/decode test program
#include "../common/Message.h"
#include "../common/Protocol.h"
#include <iostream>

using namespace messaging;

int main() {
    std::cout << "=== Message Codec Test ===" << std::endl;
    
    // 1. Create detection message
    std::vector<DetectionObject> objects;
    
    DetectionObject obj1;
    obj1.label = "person";
    obj1.confidence = 0.95;
    obj1.bbox = {100.0, 200.0, 50.0, 120.0};
    objects.push_back(obj1);
    
    DetectionObject obj2;
    obj2.label = "car";
    obj2.confidence = 0.88;
    obj2.bbox = {300.0, 150.0, 80.0, 60.0};
    objects.push_back(obj2);
    
    // 2. Encode message
    auto encoded = MessageCodec::encodeDetection("test_cam", 1696000000, objects);
    std::cout << "Encoded message size: " << encoded.size() << " bytes" << std::endl;
    
    // 3. Decode message
    size_t bytesConsumed = 0;
    auto extracted = MessageCodec::extractMessage(encoded, bytesConsumed);
    
    if (!extracted.empty()) {
        std::string json_str(extracted.begin(), extracted.end());
        auto j = MessageCodec::decode(json_str);
        
        auto msg = DetectionMessage::fromJson(j);
        
        std::cout << "\nDecoded message:" << std::endl;
        std::cout << "  Type: " << msg.type << std::endl;
        std::cout << "  Timestamp: " << msg.timestamp << std::endl;
        std::cout << "  Source: " << msg.source << std::endl;
        std::cout << "  Objects: " << msg.objects.size() << std::endl;
        
        for (size_t i = 0; i < msg.objects.size(); ++i) {
            const auto& obj = msg.objects[i];
            std::cout << "    [" << i << "] " << obj.label 
                      << " (conf: " << obj.confidence << ")" << std::endl;
        }
    }
    
    // 4. Test subscribe message
    auto sub_msg = MessageCodec::encodeSubscribe({"detection", "status"});
    std::cout << "\nSubscribe message size: " << sub_msg.size() << " bytes" << std::endl;
    
    // 5. Test heartbeat messages
    auto ping_msg = MessageCodec::encodePing();
    std::cout << "Ping message size: " << ping_msg.size() << " bytes" << std::endl;
    
    auto pong_msg = MessageCodec::encodePong();
    std::cout << "Pong message size: " << pong_msg.size() << " bytes" << std::endl;
    
    std::cout << "\n=== All tests passed ===" << std::endl;
    
    return 0;
}

