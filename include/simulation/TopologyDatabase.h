
#pragma once

#include <unordered_map>
#include <vector>

struct TopologyLink {
    int linkID;
    int neighborID;
    double cost;
    bool active;
};

class TopologyDatabase {
private:
    std::unordered_map<int, std::vector<TopologyLink>> topology;

public:
    void updateRouterLinks(
        int routerID,
        const std::vector<TopologyLink>& links
    );

    const std::vector<TopologyLink>* getRouterLinks(
        int routerID
    ) const;

    bool hasRouter(int routerID) const;

    void clear();

    const std::unordered_map<int, std::vector<TopologyLink>>&
    getTopology() const;
};
