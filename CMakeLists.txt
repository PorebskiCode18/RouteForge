
cmake_minimum_required(VERSION 3.24)

project(RouteForge)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Catch2
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
)

FetchContent_MakeAvailable(Catch2)

# nlohmann JSON
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
)

FetchContent_MakeAvailable(nlohmann_json)

# Standalone Asio (pinned for WebSocket++ compatibility)
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG asio-1-28-2
)

FetchContent_GetProperties(asio)

if(NOT asio_POPULATED)
    FetchContent_Populate(asio)
endif()

set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include")

# WebSocket++
FetchContent_Declare(
    websocketpp
    GIT_REPOSITORY https://github.com/zaphoyd/websocketpp.git
    GIT_TAG 0.8.2
)

FetchContent_GetProperties(websocketpp)

if(NOT websocketpp_POPULATED)
    FetchContent_Populate(websocketpp)
endif()

FetchContent_GetProperties(websocketpp)

if(NOT websocketpp_POPULATED)
    FetchContent_Populate(websocketpp)
endif()

# Main application
add_executable(main
    main.cpp
    src/network/Router.cpp
    src/network/Link.cpp
    src/network/Network.cpp
    src/network/TopologyLoader.cpp
    src/routing/RoutingTable.cpp
    src/routing/RoutingEngine.cpp
    src/simulation/TopologyDatabase.cpp
    src/network/Packet.cpp
    src/network/PacketManager.cpp
    src/simulation/FailureDetector.cpp
    src/routing/RoutingProtocol.cpp
    src/simulation/AutomaticRoutingController.cpp
    src/simulation/SimulationEngine.cpp
    src/visualization/TopologyExporter.cpp
    src/visualization/VisualizationEvent.cpp
    src/visualization/VisualizationEventManager.cpp
    src/visualization/VisualizationEventSerializer.cpp
    src/visualization/VisualizationServer.cpp
)

target_include_directories(main PRIVATE
    include
    ${websocketpp_SOURCE_DIR}
    ${ASIO_INCLUDE_DIR}
)

target_compile_definitions(main PRIVATE
    ASIO_STANDALONE
)

target_link_libraries(main PRIVATE
    nlohmann_json::nlohmann_json
    ws2_32
    mswsock
)

# Unit tests
add_executable(routeforge_test
    tests/routeforge_test.cpp
    src/network/Router.cpp
    src/network/Link.cpp
    src/network/Network.cpp
    src/network/TopologyLoader.cpp
    src/routing/RoutingTable.cpp
    src/routing/RoutingEngine.cpp
    src/simulation/TopologyDatabase.cpp
    src/network/Packet.cpp
    src/network/PacketManager.cpp
    src/simulation/FailureDetector.cpp
    src/routing/RoutingProtocol.cpp
    src/simulation/AutomaticRoutingController.cpp
    src/simulation/SimulationEngine.cpp
    src/visualization/TopologyExporter.cpp
    src/visualization/VisualizationEvent.cpp
    src/visualization/VisualizationEventManager.cpp
    src/visualization/VisualizationEventSerializer.cpp
    src/visualization/VisualizationServer.cpp
)

target_include_directories(routeforge_test PRIVATE
    include
    ${websocketpp_SOURCE_DIR}
    ${ASIO_INCLUDE_DIR}
)

target_compile_definitions(routeforge_test PRIVATE
    ASIO_STANDALONE
)

target_link_libraries(routeforge_test PRIVATE
    Catch2::Catch2WithMain
    nlohmann_json::nlohmann_json
    ws2_32
    mswsock
)
