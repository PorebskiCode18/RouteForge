
#pragma once

class Router;

class Link {
private:
    int linkID;
    Router* routerA;
    Router* routerB;

    double distance;
    bool isActive;

public:
    Link(int id, Router* a, Router* b, double distance);

    int getID() const;

    Router* getOtherRouter(Router* router) const;

    double calculateCost() const;

    bool isAvailable() const;

    void breakLink();
    void restoreLink();
};
