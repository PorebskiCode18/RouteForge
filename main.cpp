
#include <iostream>
#include <string>
#include <limits>
#include <exception>

#include "network/Network.h"
#include "network/TopologyLoader.h"
#include "routing/RoutingEngine.h"

using namespace std;

void displayMenu() {
    cout << "\n====================================\n";
    cout << "          ROUTEFORGE v0.1\n";
    cout << "====================================\n";
    cout << "1. Load Network\n";
    cout << "2. View Network\n";
    cout << "3. Calculate Shortest Path\n";
    cout << "4. View Routing Table\n";
    cout << "5. Network Statistics\n";
    cout << "6. Exit\n";
    cout << "====================================\n";
    cout << "Enter command: ";
}

void displayNetwork(const Network& network) {
    cout << "\nRouters:\n";

    for (const auto& router : network.getRouters()) {
        cout << router->getName()
             << " (ID: " << router->getID() << ")\n";
    }

    cout << "\nLinks:\n";

    for (const auto& link : network.getLinks()) {
        cout << "Link " << link->getID()
             << " | Cost: " << link->calculateCost()
             << " | Active: "
             << (link->isAvailable() ? "Yes" : "No")
             << '\n';
    }
}

void calculatePath(Network& network, RoutingEngine& engine) {
    int sourceID;
    int destinationID;

    cout << "\nSource Router ID: ";
    cin >> sourceID;

    cout << "Destination Router ID: ";
    cin >> destinationID;

    Router* source = network.getRouter(sourceID);
    Router* destination = network.getRouter(destinationID);

    if (!source || !destination) {
        cout << "Invalid router ID.\n";
        return;
    }

    if (source == destination) {
        cout << "\nPath: " << source->getName();
        cout << "\nTotal Cost: 0\n";
        return;
    }

    vector<Router*> path =
        engine.getShortestPath(source, destination, network);

    if (path.empty()) {
        cout << "\nNo path found.\n";
        return;
    }

    RouteEntry* route =
        source->getRoutingTable().getRoute(destinationID);

    cout << "\nShortest Path:\n";

    for (size_t i = 0; i < path.size(); i++) {
        cout << path[i]->getName();

        if (i + 1 < path.size()) {
            cout << " -> ";
        }
    }

    cout << "\nTotal Cost: " << route->totalCost << '\n';
}

void displayRoutingTable(Network& network, RoutingEngine& engine) {
    int routerID;

    cout << "\nRouter ID: ";
    cin >> routerID;

    Router* router = network.getRouter(routerID);

    if (!router) {
        cout << "Invalid router ID.\n";
        return;
    }

    engine.calculateShortestPaths(router, network);

    cout << "\nRouting Table: " << router->getName() << '\n';

    router->getRoutingTable().printTable();
}

void displayStatistics(const Network& network) {
    int activeLinks = 0;

    for (const auto& link : network.getLinks()) {
        if (link->isAvailable()) {
            activeLinks++;
        }
    }

    cout << "\nNetwork Statistics\n";
    cout << "-------------------------\n";
    cout << "Routers: " << network.getRouters().size() << '\n';
    cout << "Links: " << network.getLinks().size() << '\n';
    cout << "Active Links: " << activeLinks << '\n';
    cout << "Inactive Links: "
         << network.getLinks().size() - activeLinks << '\n';
}

int main() {
    Network network;
    RoutingEngine engine;

    bool networkLoaded = false;
    bool running = true;

    while (running) {
        displayMenu();

        int choice;
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            continue;
        }

        switch (choice) {
            case 1: {
                string filename;

                cout << "\nEnter topology filename: ";
                cin >> filename;

                try {
                    Network newNetwork =
                        TopologyLoader::loadFromFile(
                            "../topologies/" + filename
                        );

                    network = move(newNetwork);
                    networkLoaded = true;

                    cout << "\nNetwork loaded successfully!\n";
                    cout << "Routers: "
                         << network.getRouters().size() << '\n';
                    cout << "Links: "
                         << network.getLinks().size() << '\n';
                }
                catch (const exception& e) {
                    cout << "\nError loading network: "
                         << e.what() << '\n';
                }

                break;
            }

            case 2:
                if (networkLoaded)
                    displayNetwork(network);
                else
                    cout << "\nLoad a network first.\n";
                break;

            case 3:
                if (networkLoaded)
                    calculatePath(network, engine);
                else
                    cout << "\nLoad a network first.\n";
                break;

            case 4:
                if (networkLoaded)
                    displayRoutingTable(network, engine);
                else
                    cout << "\nLoad a network first.\n";
                break;

            case 5:
                if (networkLoaded)
                    displayStatistics(network);
                else
                    cout << "\nLoad a network first.\n";
                break;

            case 6:
                running = false;
                cout << "\nShutting down RouteForge...\n";
                break;

            default:
                cout << "\nInvalid command.\n";
                break;
        }
    }

    return 0;
}
