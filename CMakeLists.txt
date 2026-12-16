
cmake_minimum_required(VERSION 3.24)

project(RouteForge)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.8.1
)

FetchContent_MakeAvailable(Catch2)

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
)

target_include_directories(main PRIVATE include)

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
)

target_include_directories(routeforge_test PRIVATE include)

target_link_libraries(routeforge_test PRIVATE Catch2::Catch2WithMain)
