
#include <iostream>
#include <string>
#include <limits>
#include <exception>

#include "network/Network.h"
#include "network/TopologyLoader.h"
#include "routing/RoutingEngine.h"
#include "simulation/FailureDetector.h"
FailureDetector failureDetector;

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
    cout << "6. Calculate All Routes\n";
    cout << "7. Deactivate Link\n";
    cout << "8. Activate Link\n";
    cout << "9. Send Heartbeat Checks\n";
    cout << "10. View Router Topology Database\n";
    cout << "15. Exit\n";
    cout << "====================================\n";
    cout << "Enter command: ";
}

// void displayNetwork(const Network& network) {
//     cout << "\nRouters:\n";

//     for (const auto& router : network.getRouters()) {
//         cout << router->getName()
//              << " (ID: " << router->getID() << ")\n";
//     }

//     cout << "\nLinks:\n";

//     for (const auto& link : network.getLinks()) {
//         cout << "Link " << link->getID()
//              << " | Cost: " << link->calculateCost()
//              << " | Active: "
//              << (link->isAvailable() ? "Yes" : "No")
//              << '\n';
//     }
// }

void displayNetwork(const Network& network) {
    cout << "\n========== NETWORK ADJACENCY LIST ==========\n";

    for (const auto& router : network.getRouters()) {
        cout << router->getName()
             << " (" << router->getID() << ") -> ";

        const auto& connections = router->getConnections();

        if (connections.empty()) {
            cout << "No connections";
        }

        bool firstConnection = true;

        for (Link* link : connections) {
            Router* neighbor = link->getOtherRouter(router.get());

            if (neighbor == nullptr) {
                continue;
            }

            if (!firstConnection) {
                cout << " | ";
            }

            cout << neighbor->getName()
                 << " [Link " << link->getID() << "]";

            firstConnection = false;
        }

        cout << '\n';
    }

    cout << "=============== LINKS ================\n";

    for (const auto& link : network.getLinks()) {
        cout << "Link " << link->getID()
             << " | Cost: " << link->calculateCost()
             << " | Active: "
             << (link->isAvailable() ? "Yes" : "No")
             << '\n';
    }
}

void displayTopologyDatabase(const Network& network) {
    int routerID;

    cout << "\nEnter Router ID: ";
    cin >> routerID;

    Router* router = network.getRouter(routerID);

    if (router == nullptr) {
        cout << "Invalid Router ID.\n";
        return;
    }

    const auto& database = router->getTopologyDatabase();

    cout << "\n========== LOCAL TOPOLOGY DATABASE ==========\n";
    cout << "Router: " << router->getName()
         << " (" << router->getID() << ")\n";

    const auto* links =
        database.getRouterLinks(routerID);

    if (links == nullptr || links->empty()) {
        cout << "No topology information available.\n";
        return;
    }

    cout << "\nNeighbor\tLink ID\tCost\tStatus\n";
    cout << "---------------------------------------------\n";

    for (const auto& link : *links) {
        Router* neighbor = network.getRouter(link.neighborID);

        cout << (neighbor ? neighbor->getName() : "Unknown")
             << "\t\t"
             << link.linkID << "\t"
             << link.cost << "\t"
             << (link.active ? "Active" : "Inactive")
             << '\n';
    }

    cout << "\nTotal known connections: "
         << links->size() << '\n';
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

    if (router->getRoutingTable().getRoute(routerID) == nullptr) {
        cout << "\nRouting table is empty. Calculate routes first.\n";
    }else{
        cout << "\nRouting Table: " << router->getName() << '\n';
    }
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
                if (networkLoaded){
                    engine.calculateAllRoutes(network);
                    cout << "\nAll routes calculated successfully.\n";
                } else {    
                    cout << "\nLoad a network first.\n";
                }    
                break;
            case 7:
                if (networkLoaded) {
                    int linkID;
                    cout << "\nEnter Link ID to deactivate: ";
                    cin >> linkID;

                    Link* linkToDeactivate = nullptr;

                    for (const auto& link : network.getLinks()) {
                        if (link->getID() == linkID) {
                            linkToDeactivate = link.get();
                            break;
                        }
                    }

                    if (linkToDeactivate) {
                        linkToDeactivate->breakLink();
                        cout << "Link " << linkID
                             << " deactivated successfully.\n";
                    } else {
                        cout << "Invalid Link ID.\n";
                    }
                } else {
                    cout << "\nLoad a network first.\n";
                }
                
                break;
            case 8:
                if (networkLoaded) {
                    int linkID;
                    cout << "\nEnter Link ID to activate: ";
                    cin >> linkID;

                    Link* linkToActivate = nullptr;

                    for (const auto& link : network.getLinks()) {
                        if (link->getID() == linkID) {
                            linkToActivate = link.get();
                            break;
                        }
                    }

                    if (linkToActivate) {
                        linkToActivate->restoreLink();
                        cout << "Link " << linkID
                             << " activated successfully.\n";
                    } else {
                        cout << "Invalid Link ID.\n";
                    }
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 9: {
                int routerID;

                cout << "Enter router ID to trigger heartbeat: ";
                cin >> routerID;

                Router* router = network.getRouter(routerID);

                if (router == nullptr) {
                    cout << "Invalid router ID.\n";
                    break;
                }

                failureDetector.sendHeartbeats(router);
                break;
            }
            case 10:
                if (networkLoaded) {
                    displayTopologyDatabase(network);
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 15:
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
