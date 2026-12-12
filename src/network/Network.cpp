
#include "network/Network.h"
using namespace std;

Router* Network::createRouter(
    int id,
    const string& name
) {
    routers.push_back(
        make_unique<Router>(id, name)
    );

    return routers.back().get();
}

Link* Network::createLink(
    int id,
    Router* a,
    Router* b,
    double distance
) {
    if (a == nullptr || b == nullptr || a == b ||
        distance < 0) {
        return nullptr;
    }

    links.push_back(
        make_unique<Link>(id, a, b, distance)
    );

    Link* link = links.back().get();

    a->addConnection(link);
    b->addConnection(link);

    return link;
}

Router* Network::getRouter(int id) const {
    for (const auto& router : routers) {
        if (router->getID() == id) {
            return router.get();
        }
    }

    return nullptr;
}

const vector<unique_ptr<Router>>&
Network::getRouters() const {
    return routers;
}

const vector<unique_ptr<Link>>&
Network::getLinks() const {
    return links;
}
void Network::initializeLocalTopologies() {
    for (const auto& router : routers) {
        router->initializeLocalTopology();
    }
}
