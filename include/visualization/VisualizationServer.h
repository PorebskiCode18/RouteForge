
#pragma once

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <atomic>
#include <mutex>
#include <set>
#include <string>
#include <thread>

class VisualizationServer {
private:
    using WebSocketServer =
        websocketpp::server<websocketpp::config::asio>;

    using ConnectionHandle = websocketpp::connection_hdl;

    WebSocketServer server;
    std::thread serverThread;
    std::atomic<bool> running{false};

    std::set<
        ConnectionHandle,
        std::owner_less<ConnectionHandle>
    > connections;

    std::mutex connectionMutex;
    std::atomic<bool> verboseMode{false};
public:
    VisualizationServer();
    ~VisualizationServer();

    void start(int port);
    void stop();

    bool isRunning() const;

    void broadcastMessage(const std::string& message);
    void setVerboseMode(bool enabled);
};
