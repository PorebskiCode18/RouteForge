
#include <iostream>
#include <string>
#include <limits>
#include <exception>
#include <iomanip>
#include <mutex>

#include "network/Network.h"
#include "network/TopologyLoader.h"
#include "routing/RoutingEngine.h"
#include "simulation/FailureDetector.h"
#include "simulation/AutomaticRoutingController.h"
#include "simulation/SimulationEngine.h"
#include "visualization/TopologyExporter.h"
#include "visualization/VisualizationEventSerializer.h"
#include "visualization/VisualizationServer.h"

FailureDetector failureDetector;

using namespace std;

void displayMenu(bool automaticMode,bool verboseMode) {
    cout << "\n====================================\n";
    cout << "          ROUTEFORGE v2.0\n";
    cout << "====================================\n";

    cout << "---------- Network Setup -----------\n";
    cout << "1. Load Network\n";
    cout << "2. View Network\n";
    cout << "3. Network Statistics\n";

    cout << "\n---------- Routing Operations ------\n";
    cout << "4. Calculate Shortest Path (Static)\n";
    cout << "5. Calculate All Routes (Static)\n";
    cout << "6. Calculate All Routes (Dynamic)\n";

    cout << "\n---------- Routing Information -----\n";
    cout << "7. View Routing Table\n";
    cout << "8. View Router Topology Database\n";

    cout << "\n---------- Link Management ---------\n";
    cout << "9. Deactivate Link\n";
    cout << "10. Activate Link\n";

    cout << "\n---------- Routing Control ---------\n";
    cout << "11. Run Manual Heartbeat Checks\n";
    cout << "12. Switch Mode (Enabled:"
        << (automaticMode ? "Automatic" : "Manual")
        << ")\n";
    cout << "13. Switch Output Mode ("
        << (verboseMode ? "Verbose" : "Quiet")
        << ")\n";
    cout << "\n---------- Data Simulation ---------\n";
    cout << "14. Send Message Through Network\n";
    cout << "15. Generate Traffic Load\n";
    cout << "16. Process Pending Traffic\n";
    cout << "17. View Traffic Statistics\n";
    cout << "\n---------- Project Info ---------\n";
    cout << "\n18. About RouteForge\n";
    cout << "\n19. Exit\n";
    cout << "====================================\n";
    cout << "Enter command: ";
}
void displayAboutInfo() {
    cout << "\n";
    cout << "====================================================\n";
    cout << "                  ABOUT ROUTEFORGE\n";
    cout << "====================================================\n";

    // PROJECT OVERVIEW
    cout << "\n[1] PROJECT OVERVIEW\n";
    cout << "----------------------------------------------------\n";
    cout << "RouteForge is a C++ network routing simulator designed\n";
    cout << "to demonstrate how routers communicate, exchange network\n";
    cout << "information, detect link failures, and calculate optimal\n";
    cout << "routes across a simulated network.\n\n";

    cout << "The simulator uses a link-state routing approach inspired\n";
    cout << "by protocols such as OSPF (Open Shortest Path First).\n";
    cout << "It allows users to observe how network topology changes\n";
    cout << "affect routing decisions and connectivity.\n";

    cout << "The visualization is built on a React base, making use of \n";
    cout << "a direct websocket connection from back end to front end to \n";
    cout << "send data with time stamps. This allows for the recreation \n";
    cout << "of a strong visualization in simulated order. \n";


    // ROUTING MODES
    cout << "\n[2] ROUTING MODES\n";
    cout << "----------------------------------------------------\n";

    cout << "MANUAL MODE\n";
    cout << "- The user manually triggers heartbeat checks.\n";
    cout << "- The user manually calculates dynamic routes.\n";
    cout << "- Link failures and restorations require user-triggered\n";
    cout << "  heartbeat checks before routers recognize the changes.\n";
    cout << "- Detailed output can be enabled through Verbose Mode.\n\n";

    cout << "AUTOMATIC MODE\n";
    cout << "- Heartbeat checks run automatically in the background.\n";
    cout << "- Routers detect changes in neighboring link availability.\n";
    cout << "- Updated Link-State Advertisements are flooded through\n";
    cout << "  the network when topology changes are detected.\n";
    cout << "- Dynamic routing tables are recalculated automatically.\n";
    cout << "- Automatic mode always runs quietly.\n";


    // STATIC VS. DYNAMIC ROUTING
    cout << "\n[3] STATIC VS. DYNAMIC ROUTING\n";
    cout << "----------------------------------------------------\n";

    cout << "STATIC ROUTING\n";
    cout << "- Calculates shortest paths using the loaded network's\n";
    cout << "  physical topology and link costs.\n";
    cout << "- Uses the network's current link availability.\n";
    cout << "- Calculates routes centrally using the Network object.\n";
    cout << "- Does not rely on router topology databases or LSA\n";
    cout << "  propagation.\n";
    cout << "- Useful for establishing a baseline for shortest paths.\n\n";

    cout << "DYNAMIC ROUTING\n";
    cout << "- Calculates shortest paths using each router's local\n";
    cout << "  Link-State Database (LSDB).\n";
    cout << "- Routers learn network topology through Link-State\n";
    cout << "  Advertisements (LSAs).\n";
    cout << "- Uses distributed topology information rather than\n";
    cout << "  directly accessing the complete physical network.\n";
    cout << "- Can adapt to link failures and restored connections\n";
    cout << "  after topology updates are propagated.\n";
    cout << "- Demonstrates the behavior of link-state routing.\n";

    // HOW TO USE ROUTEFORGE
    cout << "\n[4] HOW TO USE ROUTEFORGE\n";
    cout << "----------------------------------------------------\n";
    cout << "1. Load Network:\n";
    cout << "   Load a topology file (---.txt) to create the simulated network. \n";
    cout << "   Note: To create a topology file, see Topology15.txt for examples. \n\n";

    cout << "2. Inspect Network:\n";
    cout << "   View the network layout, statistics, and router\n";
    cout << "   topology databases.\n\n";

    cout << "3. Calculate Routes:\n";
    cout << "   Use static routing to calculate shortest paths directly\n";
    cout << "   from the loaded network topology.\n";
    cout << "   Use dynamic routing to calculate routes using each\n";
    cout << "   router's local topology database.\n\n";

    cout << "4. Simulate Link Failures:\n";
    cout << "   Deactivate or activate links to simulate network\n";
    cout << "   failures and restored connectivity.\n\n";

    cout << "5. Select Routing Mode:\n";
    cout << "   Use Manual Mode to control heartbeat checks and route\n";
    cout << "   calculations yourself, or Automatic Mode to let the\n";
    cout << "   simulator handle these operations.\n\n";

    cout << "6. Inspect Routing Information:\n";
    cout << "   View routing tables to observe how routes change\n";
    cout << "   following network topology updates.\n";

     cout << "7. Send Messages:\n";
    cout << "   Send individual messages between routers and observe\n";
    cout << "   how packets are forwarded through the network using\n";
    cout << "   dynamically calculated routing tables.\n\n";

    cout << "8. Generate Network Traffic:\n";
    cout << "   Generate multiple packets between selected routers.\n";
    cout << "   Configure packet count, packet size, and injection\n";
    cout << "   interval to simulate different traffic conditions.\n\n";

    cout << "9. Process Pending Traffic:\n";
    cout << "   Advance the discrete-event simulation to process\n";
    cout << "   packet injections, transmissions, and arrivals.\n\n";

    cout << "10. View Traffic Statistics:\n";
    cout << "    Review packet delivery rates, dropped packets,\n";
    cout << "    transmission latency, and total delivered data.\n\n";

    cout << "11. Configure Output Mode:\n";
    cout << "    Enable Verbose Mode to display detailed packet\n";
    cout << "    forwarding information, or Quiet Mode to reduce\n";
    cout << "    console output during traffic simulations.\n";


    // NETWORKING CONCEPTS
    cout << "\n[5] NETWORKING CONCEPTS\n";
    cout << "----------------------------------------------------";

    cout << "\n\nDIJKSTRA'S ALGORITHM\n";
    cout << "Calculates the shortest path between routers based on\n";
    cout << "the cumulative cost of network links.\n";

    cout << "\nHEARTBEAT CHECKS\n";
    cout << "Routers periodically send heartbeat requests to their\n";
    cout << "direct neighbors to determine link availability.\n";

    cout << "\nLINK-STATE ADVERTISEMENTS (LSAs)\n";
    cout << "Routers distribute information about their local network\n";
    cout << "connections when topology changes are detected.\n";

    cout << "\nLINK-STATE DATABASE (LSDB)\n";
    cout << "Stores the topology information learned by each router\n";
    cout << "through received Link-State Advertisements.\n";

    cout << "\nDYNAMIC ROUTING\n";
    cout << "Each router calculates routes using its own local\n";
    cout << "topology database rather than a single centralized table.\n";

    cout << "\n[6] SIMULATION ENGINE\n";
    cout << "----------------------------------------------------\n";

    cout << "DISCRETE-EVENT SIMULATION\n";
    cout << "RouteForge uses a discrete-event simulation engine to\n";
    cout << "manage packet transmission, arrival, and injection.\n";

    cout << "\nSIMULATION CLOCK\n";
    cout << "A global simulation clock tracks the passage of simulated\n";
    cout << "time independently of real-world execution time.\n";

    cout << "\nPACKET QUEUEING\n";
    cout << "Routers maintain independent outgoing interface queues.\n";
    cout << "Packets are transmitted according to link bandwidth,\n";
    cout << "propagation delay, and available queue capacity.\n";

    cout << "\nTRAFFIC GENERATION\n";
    cout << "Multiple traffic loads can be generated and processed\n";
    cout << "to demonstrate network congestion, packet delivery,\n";
    cout << "and queue overflow.\n";

        // NETWORK VISUALIZATION
    cout << "\n[7] NETWORK VISUALIZATION\n";
    cout << "----------------------------------------------------\n";

    cout << "REAL-TIME GRAPHICAL INTERFACE\n";
    cout << "RouteForge includes a web-based network visualization\n";
    cout << "built with React and react-force-graph-2d.\n";
    cout << "The visualization communicates with the C++ simulation\n";
    cout << "engine through a WebSocket connection, receiving\n";
    cout << "timestamped events and simulation data.\n";

    cout << "\nNETWORK TOPOLOGY\n";
    cout << "- Displays routers as nodes and network connections as links.\n";
    cout << "- Allows users to inspect individual routers and connections.\n";
    cout << "- Reflects link activation and failure states.\n";

    cout << "\nLIVE SIMULATION ACTIVITY\n";
    cout << "- Animates packet movement between routers.\n";
    cout << "- Displays heartbeat activity and link-state events.\n";
    cout << "- Visualizes queue activity and congestion through\n";
    cout << "  link colors and widths.\n";
    cout << "- Provides configurable visualization layers.\n";

    cout << "\nMONITORING AND ANALYTICS\n";
    cout << "- Displays packet delivery and drop statistics.\n";
    cout << "- Tracks traffic loads and transmission latency.\n";
    cout << "- Provides dedicated Network, Simulation, and\n";
    cout << "  Statistics dashboard views.\n";
    cout << "- Includes an event log for reviewing simulation activity.\n";

    cout << "\nBASIC SETUP\n";
    cout << "- Navigate to the visualization directory.\n";
    cout << "- Run 'npm run dev' to start the React application.\n";
    cout << "- Keep the visualization and C++ simulator running\n";
    cout << "  to receive live simulation updates.\n";


    // PROJECT SCOPE
    cout << "\n[8] PROJECT SCOPE AND LIMITATIONS\n";
    cout << "----------------------------------------------------\n";
    cout << "- RouteForge is an educational network simulation.\n";
    cout << "- Routing behavior is inspired by link-state protocols.\n";
    cout << "- Packet transmission and LSA flooding are simulated.\n";
    cout << "- The project does not implement a complete production\n";
    cout << "  OSPF protocol or real-world IP packet forwarding.\n";
    cout << "- Link costs determine the shortest available paths.\n";

    cout << "\n[9] CREDITS\n";
    cout << "----------------------------------------------------\n";
    cout << "Developed by: Damian Porebski\n";
    cout << "Email: damianfc37@gmail.com\n";
    cout << "GitHub: https://github.com/PorebskiCode18/RouteForge\n";
    cout << "LinkedIn: https://www.linkedin.com/in/damian-porebski37/\n";
    cout << "\n====================================================\n";
    cout << "             END OF ROUTEFORGE GUIDE\n";
    cout << "====================================================\n";
}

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
    const auto& topology = database.getTopology();

    cout << "\n========== LOCAL TOPOLOGY DATABASE ==========\n";
    cout << "Router: " << router->getName()
         << " (" << router->getID() << ")\n";

    if (topology.empty()) {
        cout << "No topology information available.\n";
        return;
    }

    int totalConnections = 0;

    for (const auto& [advertisingRouterID, links] : topology) {
        Router* advertisingRouter =
            network.getRouter(advertisingRouterID);

        cout << "\nInformation advertised by "
             << (advertisingRouter
                    ? advertisingRouter->getName()
                    : "Unknown")
             << " (ID: " << advertisingRouterID << ")\n";

        cout << "Neighbor\tLink ID\tCost\tStatus\n";
        cout << "---------------------------------------------\n";

        for (const auto& link : links) {
            Router* neighbor = network.getRouter(link.neighborID);

            cout << (neighbor ? neighbor->getName() : "Unknown")
                 << "\t\t"
                 << link.linkID << "\t"
                 << link.cost << "\t"
                 << (link.active ? "Active" : "Inactive")
                 << '\n';

            totalConnections++;
        }
    }

    cout << "\nTotal known connections: "
         << totalConnections << '\n';
}

void displayTrafficStatistics(const SimulationEngine& simulationEngine) {
    const auto& statistics = simulationEngine.getTrafficStatistics();

    if (statistics.empty()) {
        cout << "\nNo traffic statistics available.\n";
        return;
    }

    cout << "\n========== TRAFFIC STATISTICS ==========\n";

    for (const auto& [loadID, stats] : statistics) {
        double deliveryRate = 0.0;
        double averageLatency = 0.0;

        if (stats.packetsScheduled > 0) {
            deliveryRate =
                (static_cast<double>(stats.packetsDelivered) /
                 stats.packetsScheduled) * 100.0;
        }

        if (stats.packetsDelivered > 0) {
            averageLatency =
                stats.totalLatencyMs / stats.packetsDelivered;
        }

        cout << "\nTraffic Load #" << loadID << "\n";
        cout << "-----------------------------\n";
        cout << "Packets scheduled: " << stats.packetsScheduled << "\n";
        cout << "Packets injected:  " << stats.packetsInjected << "\n";
        cout << "Packets delivered: " << stats.packetsDelivered << "\n";
        cout << "Packets dropped:   " << stats.packetsDropped << "\n";

        cout << fixed << setprecision(3);

        cout << "Delivery rate:     "
             << deliveryRate << "%\n";

        cout << "Average latency:   "
             << averageLatency << " ms\n";

        cout << "Maximum latency:   "
             << stats.maximumLatencyMs << " ms\n";

        cout << "Bytes delivered:   "
             << stats.totalBytesDelivered << " bytes\n";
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
    SimulationEngine simulationEngine;
    VisualizationServer visualizationServer;
    visualizationServer.start(9002);
    int nextLoadID = 1;
    mutex networkMutex;

    AutomaticRoutingController automaticController(
        network,
        engine,
        failureDetector,
        networkMutex
    );

    bool automaticMode = false;
    bool verboseMode = false;

    bool networkLoaded = false;
    bool running = true;

    while (running) {
        displayMenu(automaticMode,verboseMode);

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

                bool wasAutomatic = automaticMode;

                if (wasAutomatic) {
                    automaticController.stop();
                    automaticMode = false;
                }

                try {
                    Network newNetwork =
                        TopologyLoader::loadFromFile(
                            "../topologies/" + filename,verboseMode
                        );

                    {
                        lock_guard<mutex> lock(networkMutex);
                        network = move(newNetwork);
                        networkLoaded = true;
                        // Reset the simulation for the newly loaded network.
                        simulationEngine.clear();

                        // Give every router access to the shared simulation engine.
                        for (const auto& router : network.getRouters()) {
                            router->setSimulationEngine(&simulationEngine);
                        }

                        if (TopologyExporter::saveTopology(
                                network,
                                "../visualization/public/topology.json"
                            )) {
                            cout << "\nVisualization topology exported successfully!\n";
                        }
                        else {
                            cerr << "\nFailed to export visualization topology.\n";
                        }

                            cout << "\nNetwork loaded successfully!\n";
                        cout << "Routers: "
                            << network.getRouters().size() << '\n';
                        cout << "Links: "
                            << network.getLinks().size() << '\n';
                    }
                }
                catch (const exception& e) {
                    cout << "\nError loading network: "
                        << e.what() << '\n';
                }

                if (wasAutomatic && networkLoaded) {
                    automaticController.start();
                    automaticMode = true;
                }

                break;
            }

            case 2:
                if (networkLoaded) {
                    lock_guard<mutex> lock(networkMutex);
                    displayNetwork(network);
                } else {
                    cout << "\nLoad a network first.\n";
                }    
                break;

            case 4:
                if (networkLoaded){
                lock_guard<mutex> lock(networkMutex);
                    calculatePath(network, engine);
                }else{
                    cout << "\nLoad a network first.\n";
                }
                break;

            case 7:
                if (networkLoaded){
                    lock_guard<mutex> lock(networkMutex);
                    displayRoutingTable(network, engine);
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;

            case 3:
                if (networkLoaded){
                    lock_guard<mutex> lock(networkMutex);
                    displayStatistics(network);
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 5:
                if (networkLoaded){
                    lock_guard<mutex> lock(networkMutex);
                    engine.calculateAllRoutes(network);
                    cout << "\nAll routes calculated successfully.\n";
                } else {    
                    cout << "\nLoad a network first.\n";
                }    
                break;
            case 9:
                if (networkLoaded) {
                    lock_guard<mutex> lock(networkMutex);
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

                        VisualizationEvent event;
                        event.type = VisualizationEventType::LINK_FAILED;
                        event.timestampMs = simulationEngine.getCurrentTime();
                        event.linkID = linkID;
                        event.details = "Link deactivated manually";

                        simulationEngine.getVisualizationEvents().publishEvent(event);

                        auto events =
                            simulationEngine.getVisualizationEvents().consumeEvents();

                        if (!events.empty()) {
                            nlohmann::json serializedEvents =
                                VisualizationEventSerializer::serializeEvents(events);

                            visualizationServer.broadcastMessage(serializedEvents.dump());

                            cout << "Link event broadcast to React.\n";
                        }

                        cout << "Link " << linkID
                            << " deactivated successfully.\n";
                    }
                    else {
                        cout << "Invalid Link ID.\n";
                    }
                } else {
                    cout << "\nLoad a network first.\n";
                }
                
                break;
            case 10:
                if (networkLoaded) {
                    lock_guard<mutex> lock(networkMutex);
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

                        VisualizationEvent event;
                        event.type = VisualizationEventType::LINK_RESTORED;
                        event.timestampMs = simulationEngine.getCurrentTime();
                        event.linkID = linkID;
                        event.details = "Link restored manually";

                        simulationEngine.getVisualizationEvents().publishEvent(event);

                        auto events =
                            simulationEngine.getVisualizationEvents().consumeEvents();

                        if (!events.empty()) {
                            nlohmann::json serializedEvents =
                                VisualizationEventSerializer::serializeEvents(events);

                            visualizationServer.broadcastMessage(serializedEvents.dump());

                            cout << "Link restoration event broadcast to React.\n";
                        }

                        cout << "Link " << linkID
                            << " activated successfully.\n";
                    } else {
                        cout << "Invalid Link ID.\n";
                    }
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 11: {
                if (!networkLoaded) {
                    cout << "\nLoad a network first.\n";
                    break;
                }
                if (automaticMode) {
                    cout << "\nHeartbeat checks are handled automatically.\n";
                    break;
                }

                int routerID;

                cout << "Enter router ID to trigger heartbeat: ";
                cin >> routerID;

                {
                    lock_guard<mutex> lock(networkMutex);

                    Router* router = network.getRouter(routerID);

                    if (router == nullptr) {
                        cout << "Invalid router ID.\n";
                        break;
                    }

                    failureDetector.sendHeartbeats(router,verboseMode);
                    // Retrieve and broadcast heartbeat visualization events.
                    auto events =
                        simulationEngine.getVisualizationEvents().consumeEvents();

                    if (!events.empty()) {
                        nlohmann::json serializedEvents =
                            VisualizationEventSerializer::serializeEvents(events);

                        visualizationServer.broadcastMessage(serializedEvents.dump());
                    }
                }

                break;
            }
            case 8:
                if (networkLoaded) {
                    lock_guard<mutex> lock(networkMutex);
                    displayTopologyDatabase(network);
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 6:
                if (automaticMode) {
                    cout << "\nDynamic routing is handled automatically.\n";
                    break;
                }

                if (networkLoaded) {
                    lock_guard<mutex> lock(networkMutex);

                    engine.calculateAllDynamicRoutes(network);

                    cout << "\nAll dynamic routes calculated successfully.\n";
                } else {
                    cout << "\nLoad a network first.\n";
                }
                break;
            case 12:
                if (!networkLoaded) {
                    cout << "\nLoad a network first.\n";
                    break;
                }

                if (automaticMode) {
                    automaticController.stop();
                    automaticMode = false;

                    cout << "\nSwitched to MANUAL mode.\n";
                } else {
                    automaticController.start();
                    automaticMode = true;

                    cout << "\nSwitched to AUTOMATIC mode.\n";
                }

                break;
            case 13:
                verboseMode = !verboseMode;

                cout << "\nVerbose output "
                    << (verboseMode ? "ENABLED" : "DISABLED")
                    << ".\n";

                break;
            case 14: {
                if (!networkLoaded) {
                    cout << "\nLoad a network first.\n";
                    break;
                }

                int sourceID;
                int destinationID;
                int maxHops = 64;
                string message;
                string hopInput;

                cout << "\nEnter source router ID: ";
                cin >> sourceID;

                cout << "Enter destination router ID: ";
                cin >> destinationID;

                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                cout << "Enter your message: ";
                getline(cin, message);

                if (message.empty()) {
                    cout << "Message cannot be empty.\n";
                    break;
                }

                cout << "Maximum hops (press Enter for 64): ";
                getline(cin, hopInput);

                if (!hopInput.empty()) {
                    try {
                        size_t charactersRead;
                        int requestedHops = stoi(hopInput, &charactersRead);

                        if (charactersRead != hopInput.size() ||
                            requestedHops <= 0) {
                            cout << "Invalid hop limit.\n";
                            break;
                        }

                        maxHops = requestedHops;
                    }
                    catch (const exception&) {
                        cout << "Invalid hop limit.\n";
                        break;
                    }
                }

                // Lock only while accessing the network and routing tables.
                {
                    lock_guard<mutex> lock(networkMutex);

                    Router* source = network.getRouter(sourceID);
                    Router* destination = network.getRouter(destinationID);

                    if (source == nullptr || destination == nullptr) {
                        cout << "Invalid source or destination router ID.\n";
                        break;
                    }

                    // Submit the packet to the simulation.
                    bool sent = source->sendMessage(
                        destinationID,
                        message,
                        maxHops
                    );

                    if (!sent) {
                        cout << "Message could not be submitted.\n";
                        break;
                    }

                    // Process transmissions and arrivals until the
                    // simulation has no more pending events.
                    simulationEngine.processEvents(true);

                    cout << "\n========== SIMULATION RESULTS ==========\n";
                    cout << "Simulation time: "
                        << simulationEngine.getCurrentTime()
                        << " ms\n";
                }

                break;
            }
            case 15: {
                if (!networkLoaded) {
                    cout << "\nLoad a network first.\n";
                    break;
                }

                int sourceID;
                int destinationID;
                int packetCount;
                size_t packetSizeBytes;
                double intervalMs;

                cout << "\n========== TRAFFIC GENERATOR ==========\n";

                cout << "Source router ID: ";
                cin >> sourceID;

                cout << "Destination router ID: ";
                cin >> destinationID;

                cout << "Number of packets: ";
                cin >> packetCount;

                cout << "Packet size (bytes): ";
                cin >> packetSizeBytes;

                cout << "Injection interval (ms): ";
                cin >> intervalMs;

                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "\nInvalid input.\n";
                    break;
                }

                if (packetCount <= 0 ||
                    packetSizeBytes == 0 ||
                    intervalMs < 0.0) {
                    cout << "\nInvalid traffic load configuration.\n";
                    break;
                }
                nlohmann::json statisticsMessage;
                nlohmann::json queueStatisticsMessage;
                bool statisticsReady = false;
                {
                    lock_guard<mutex> lock(networkMutex);

                    Router* source = network.getRouter(sourceID);
                    Router* destination = network.getRouter(destinationID);

                    if (source == nullptr || destination == nullptr) {
                        cout << "\nInvalid source or destination router ID.\n";
                        break;
                    }

                    int loadID = nextLoadID++;
                    double startTime = simulationEngine.getCurrentTime();

                    int scheduledPackets = 0;

                    for (int i = 0; i < packetCount; i++) {
                        Packet packet(
                            sourceID,
                            destinationID,
                            PacketType::DATA
                        );

                        packet.sizeBytes = packetSizeBytes;
                        packet.loadID = loadID;

                        packet.message =
                            "Traffic Load " + to_string(loadID) +
                            " - Packet " + to_string(i + 1);

                        double injectionTime =
                            startTime + (i * intervalMs);

                        if (simulationEngine.schedulePacket(
                            source,
                            packet,
                            injectionTime
                        )) {
                            scheduledPackets++;
                        }
                    }

                    cout << "\n========== LOAD SCHEDULED ==========\n";
                    cout << "Load ID: " << loadID << "\n";
                    cout << "Source: R" << sourceID << "\n";
                    cout << "Destination: R" << destinationID << "\n";
                    cout << "Packets scheduled: " << scheduledPackets << "\n";
                    cout << "Packet size: " << packetSizeBytes << " bytes\n";
                    cout << "Injection interval: " << intervalMs << " ms\n";
                    cout << "Starting simulation time: " << startTime << " ms\n";
                    statisticsMessage =
                        VisualizationEventSerializer::serializeTrafficStatistics(
                            simulationEngine
                        );
                    queueStatisticsMessage =
                        VisualizationEventSerializer::serializeQueueStatistics(network);
                    statisticsReady = true;
                    
                }
                if (statisticsReady) {
                    visualizationServer.broadcastMessage(
                        statisticsMessage.dump()
                    );
                }
                visualizationServer.broadcastMessage(
                    queueStatisticsMessage.dump()
                );

                break;
            }
            
            case 16: {
                if (!networkLoaded) {
                    cout << "\nLoad a network first.\n";
                    break;
                }

                std::vector<VisualizationEvent> events;
                std::vector<nlohmann::json> queueSnapshots;
                nlohmann::json statisticsMessage;
                

                {
                    lock_guard<mutex> lock(networkMutex);

                    if (!simulationEngine.hasPendingEvents()) {
                        cout << "\nNo pending traffic to process.\n";
                        break;
                    }

                    cout << "\n========== PROCESSING TRAFFIC ==========\n";

                    cout << "Starting simulation time: "
                        << simulationEngine.getCurrentTime()
                        << " ms\n";

                    simulationEngine.processEvents(false, [&]() {
                        queueSnapshots.push_back(
                            VisualizationEventSerializer::serializeQueueStatistics(network)
                        );

                    });

                    events =
                        simulationEngine.getVisualizationEvents().consumeEvents();

                    statisticsMessage =
                        VisualizationEventSerializer::serializeTrafficStatistics(
                            simulationEngine
                        );
                    

                    cout << "\n========== SIMULATION RESULTS ==========\n";

                    cout << "Simulation completed.\n";

                    cout << "Final simulation time: "
                        << simulationEngine.getCurrentTime()
                        << " ms\n";
                }

                // Broadcast after releasing networkMutex.
                if (!events.empty()) {
                    nlohmann::json serializedEvents =
                        VisualizationEventSerializer::serializeEvents(events);

                    visualizationServer.broadcastMessage(
                        serializedEvents.dump()
                    );

                    cout << "\nBroadcast " << events.size()
                        << " visualization events to React.\n";
                }

                visualizationServer.broadcastMessage(
                    statisticsMessage.dump()
                );
                // Broadcast queue snapshots after releasing networkMutex.
                for (const auto& snapshot : queueSnapshots) {
                    visualizationServer.broadcastMessage(
                        snapshot.dump()
                    );
                }

                break;
            }


            case 17: {
                displayTrafficStatistics(simulationEngine);
                break;
            }
            case 18:
                displayAboutInfo();
                break;
            case 19:
                automaticController.stop();
                automaticMode = false;
                running = false;
                cout << "\nShutting down RouteForge...\n";
                break;
            default:
                cout << "\nInvalid command.\n";
                break;
        }
    }
    visualizationServer.stop();
    return 0;
}
