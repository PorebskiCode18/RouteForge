#include "visualization/VisualizationServer.h"

#include <iostream>
#include <vector>

VisualizationServer::VisualizationServer() {
    server.init_asio();
    server.set_reuse_addr(true);
    setVerboseMode(false);

    server.set_open_handler([this](ConnectionHandle handle) {
        {
            std::lock_guard<std::mutex> lock(connectionMutex);
            connections.insert(handle);
        }

        if (verboseMode.load()) {
            std::cout << "React visualization connected.\n";
        }
    });

    server.set_close_handler([this](ConnectionHandle handle) {
        {
            std::lock_guard<std::mutex> lock(connectionMutex);
            connections.erase(handle);
        }

        if (verboseMode.load()) {
            std::cout << "React visualization disconnected.\n";
        }
    });
}

VisualizationServer::~VisualizationServer() {
    stop();
}

void VisualizationServer::start(int port) {
    if (running) {
        return;
    }

    try {
        server.listen(port);
        server.start_accept();

        running = true;

        serverThread = std::thread([this]() {
            try {
                server.run();
            }
            catch (const std::exception& exception) {
                if (verboseMode){
                    std::cerr << "WebSocket server error: "
                            << exception.what() << '\n';
                }          
            }

            running = false;
        });

        if (verboseMode.load()) {
            std::cout << "Visualization server listening on port "
                    << port << '\n';
        }
    }
    catch (const std::exception& exception) {
        running = false;
        if (verboseMode){
            std::cerr << "Failed to start visualization server: "
                    << exception.what() << '\n';
        }
    }
}

void VisualizationServer::stop() {
    if (serverThread.joinable()) {
        server.stop_listening();
        server.stop();
        serverThread.join();
    }

    running = false;

    std::lock_guard<std::mutex> lock(connectionMutex);
    connections.clear();
    
    std::cout << "Visualization server stopped.\n";
}

bool VisualizationServer::isRunning() const {
    return running;
}

void VisualizationServer::broadcastMessage(
    const std::string& message
) {
    std::vector<ConnectionHandle> activeConnections;

    {
        std::lock_guard<std::mutex> lock(connectionMutex);

        activeConnections.assign(
            connections.begin(),
            connections.end()
        );
    }

    for (const auto& handle : activeConnections) {
        websocketpp::lib::error_code error;

        server.send(
            handle,
            message,
            websocketpp::frame::opcode::text,
            error
        );
        if (verboseMode){
            if (error) {
                std::cerr << "WebSocket send error: "
                        << error.message() << '\n';
            }
        }
    }
}
void VisualizationServer::setVerboseMode(bool enabled) {
    verboseMode.store(enabled);
    if (enabled) {
        server.set_access_channels(websocketpp::log::alevel::all);
        server.set_error_channels(websocketpp::log::elevel::all);
    } else {
        server.clear_access_channels(websocketpp::log::alevel::all);
        server.clear_error_channels(websocketpp::log::elevel::all);
    }
}
