
#pragma once

#include <vector>
#include <memory>
#include <string>

#include "network/Router.h"
#include "network/Link.h"

class Network {
private:
    std::vector<std::unique_ptr<Router>> routers;
    std::vector<std::unique_ptr<Link>> links;

public:
    Router* createRouter(int id, const std::string& name);

    Link* createLink(
        int id,
        Router* a,
        Router* b,
        double distance
    );

    Router* getRouter(int id) const;

    const std::vector<std::unique_ptr<Router>>&
    getRouters() const;

    const std::vector<std::unique_ptr<Link>>&
    getLinks() const;
    void initializeLocalTopologies(bool verbose);
};
