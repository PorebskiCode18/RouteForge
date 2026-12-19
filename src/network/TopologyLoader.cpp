
#include "network/TopologyLoader.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
using namespace std;

Network TopologyLoader::loadFromFile(const string& filename,bool verbose) {
    ifstream file(filename);

    if (!file.is_open()) {
        throw runtime_error(
            "Unable to open topology file: " + filename
        );
    }

    Network network;

    unordered_set<int> routerIDs;
    unordered_set<int> linkIDs;

    string line;
    int lineNumber = 0;

    while (getline(file, line)) {
        lineNumber++;

        // Skip empty lines
        if (line.empty()) {
            continue;
        }

        // Skip comments
        if (line[0] == '#') {
            continue;
        }

        stringstream ss(line);
        string type;

        ss >> type;

        try {
            if (type == "ROUTER") {
                int id;
                string name;

                if (!(ss >> id >> name)) {
                    throw runtime_error(
                        "Invalid ROUTER definition"
                    );
                }

                // Prevent duplicate router IDs
                if (!routerIDs.insert(id).second) {
                    throw runtime_error(
                        "Duplicate router ID: " + to_string(id)
                    );
                }

                network.createRouter(id, name);
            }

            else if (type == "LINK") {
                int id;
                int routerAID;
                int routerBID;
                double cost;

                if (!(ss >> id >> routerAID >> routerBID >> cost)) {
                    throw runtime_error(
                        "Invalid LINK definition"
                    );
                }

                // Prevent duplicate link IDs
                if (!linkIDs.insert(id).second) {
                    throw runtime_error(
                        "Duplicate link ID: " + to_string(id)
                    );
                }

                Router* routerA = network.getRouter(routerAID);
                Router* routerB = network.getRouter(routerBID);

                if (!routerA || !routerB) {
                    throw runtime_error(
                        "LINK references nonexistent router"
                    );
                }

                network.createLink(
                    id,
                    routerA,
                    routerB,
                    cost
                );
                
            }

            else {
                throw runtime_error(
                    "Unknown definition: " + type
                );
            }
        }

        catch (const exception& e) {
            throw runtime_error(
                "Line " + to_string(lineNumber) +
                ": " + e.what()
            );
        }
    }
    network.initializeLocalTopologies(verbose);

    file.close();

    return network;
}
