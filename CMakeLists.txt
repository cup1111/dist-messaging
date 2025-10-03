cmake_minimum_required(VERSION 3.16)
project(DistributedMessaging VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 查找依赖
find_package(Boost REQUIRED COMPONENTS system)

# nlohmann_json (header-only)
find_package(nlohmann_json 3.2.0 QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found, using FetchContent")
    include(FetchContent)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

# ========== Common Library ==========
add_library(messaging_common STATIC
    common/Message.cpp
)

target_include_directories(messaging_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(messaging_common PUBLIC
    nlohmann_json::nlohmann_json
)

# ========== Server Executable ==========
add_executable(server
    server/main.cpp
    server/Server.cpp
    server/Session.cpp
    server/Router.cpp
)

target_link_libraries(server PRIVATE
    messaging_common
    Boost::system
)

if(WIN32)
    target_link_libraries(server PRIVATE ws2_32 wsock32)
endif()

# ========== Producer Executable ==========
add_executable(producer
    producer/main.cpp
)

target_link_libraries(producer PRIVATE
    messaging_common
    Boost::system
)

if(WIN32)
    target_link_libraries(producer PRIVATE ws2_32 wsock32)
endif()

# ========== Test Programs ==========
add_executable(test_message
    examples/test_message.cpp
)

target_link_libraries(test_message PRIVATE
    messaging_common
)

# ========== Qt Client ==========
find_package(Qt6 QUIET COMPONENTS Core Widgets Network)

if(Qt6_FOUND)
    message(STATUS "Building Qt6 client")
    
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
    
    add_executable(client-qt
        client-qt/main.cpp
        client-qt/MainWindow.cpp
        client-qt/ClientConnection.cpp
    )
    
    target_link_libraries(client-qt PRIVATE
        messaging_common
        Qt6::Core
        Qt6::Widgets
        Qt6::Network
    )
    
    if(WIN32)
        set_target_properties(client-qt PROPERTIES
            WIN32_EXECUTABLE TRUE
        )
    endif()
else()
    message(WARNING "Qt6 not found, skipping client-qt build")
endif()

# ========== Installation ==========
install(TARGETS server producer test_message
    RUNTIME DESTINATION bin
)

if(TARGET client-qt)
    install(TARGETS client-qt
        RUNTIME DESTINATION bin
    )
endif()

# ========== Print Build Info ==========
message(STATUS "")
message(STATUS "========================================")
message(STATUS "  Distributed Messaging System")
message(STATUS "========================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Boost version: ${Boost_VERSION}")
if(Qt6_FOUND)
    message(STATUS "Qt6 version: ${Qt6_VERSION}")
endif()
message(STATUS "========================================")
message(STATUS "")

