#pragma once

#include <string>

namespace messaging {

// Message types
constexpr const char* MSG_TYPE_DETECTION = "detection";
constexpr const char* MSG_TYPE_SUBSCRIBE = "subscribe";
constexpr const char* MSG_TYPE_UNSUBSCRIBE = "unsubscribe";
constexpr const char* MSG_TYPE_PING = "ping";
constexpr const char* MSG_TYPE_PONG = "pong";
constexpr const char* MSG_TYPE_ACK = "ack";
constexpr const char* MSG_TYPE_ERROR = "error";

// Topics
constexpr const char* TOPIC_DETECTION = "detection";

// Protocol constants
constexpr size_t MAX_MESSAGE_SIZE = 1024 * 1024; // 1MB
constexpr size_t LENGTH_PREFIX_SIZE = 4; // 4 bytes length prefix

} // namespace messaging

