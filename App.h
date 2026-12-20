#pragma once
/*
 * ================================================================
 *  App.h  —  Application State (Order & Rider Management)
 * ================================================================
 *  Manages:
 *   • Order queue (pending → assigned → completed)
 *   • Rider pool (hash table lookup + linked list iteration)
 *   • Auto-assign logic (finds nearest available rider)
 * ================================================================
 */

#include "Graph.h"
#include <cmath>
#include <cstdio>

class App {
public:
    Graph& graph;

    // All orders stored in a DynamicArray (easy iteration for GUI)
    DynamicArray<Order>  orders;
    int                  nextOrderId;

    // Riders stored in both:
    //   hashTable (O(1) lookup by id)
    //   riderList (linked list for iteration, animation, etc.)
    HashTable            riderTable;
    LinkedList<Rider>    riderList;
    int                  nextRiderId;

    // Currently selected order id for GUI highlight
    int  selectedOrderId;
    // Current highlighted path for GUI
    Path highlightedPath;
    bool showHighlight;

    // ── MODES (for new order input) ──────────────────────────
    AppMode mode;
    int     pendingFromCity;   // -1 if not set
    int     pendingToCity;     // -1 if not set

    // Status message shown at bottom of GUI
    char statusMsg[256];

    // ─────────────────────────────────────────────────────────
    App(Graph& g) : graph(g),
                    nextOrderId(1), nextRiderId(1),
                    selectedOrderId(-1), showHighlight(false),
                    mode(AppMode::NORMAL),
                    pendingFromCity(-1), pendingToCity(-1)
    {
        statusMsg[0] = '\0';
        highlightedPath = Path();
    }

    // ─────────────────────────────────────────────────────────
    //  Spawn initial riders on the map
    // ─────────────────────────────────────────────────────────
    void initRiders() {
        spawnRider("Ali Raza",     0);  // Karachi
        spawnRider("Bilal Khan",   4);  // Multan
        spawnRider("Usman Ahmed",  5);  // Lahore
        spawnRider("Hassan Tariq", 9);  // Islamabad
        spawnRider("Faisal Mir",  10);  // Peshawar
    }

    void spawnRider(const string& name, int cityId) {
        if (!graph.validCity(cityId)) return;
        Rider r;
        r.id     = nextRiderId++;
        r.name   = name;
        r.city   = cityId;
        r.status = RiderStatus::AVAILABLE;
        r.orderId = -1;
        r.screenX = graph.cities[cityId].sx;
        r.screenY = graph.cities[cityId].sy;
        r.targetX = r.screenX;
        r.targetY = r.screenY;
        riderList.pushBack(r);
        // Store pointer in hash table (from riderList node)
        riderTable.insert(r.id, &riderList.tail->data);
    }

    // ─────────────────────────────────────────────────────────
    //  ADD ORDER (called after user picks from+to city)
    // ─────────────────────────────────────────────────────────
    bool addOrder(int fromCity, int toCity) {
        if (!graph.validCity(fromCity) || !graph.validCity(toCity)) {
            snprintf(statusMsg, sizeof(statusMsg), "Invalid source or destination.");
            return false;
        }
        if (fromCity == toCity) {
            snprintf(statusMsg, sizeof(statusMsg),
                     "Source and destination cannot be the same city!");
            return false;
        }
        Path p = graph.dijkstra(fromCity, toCity);
        if (!p.valid) {
            snprintf(statusMsg, sizeof(statusMsg),
                     "No route found between %s and %s!",
                     graph.cities[fromCity].name.c_str(),
                     graph.cities[toCity].name.c_str());
            return false;
        }
        Order ord;
        ord.id        = nextOrderId++;
        ord.fromCity  = fromCity;
        ord.toCity    = toCity;
        ord.status    = OrderStatus::PENDING;
        ord.riderId   = -1;
        ord.totalDist = p.dist;
        ord.route     = p;
        orders.pushBack(ord);

        snprintf(statusMsg, sizeof(statusMsg),
                 "Order #%d added: %s → %s (%d km)",
                 ord.id,
                 graph.cities[fromCity].name.c_str(),
                 graph.cities[toCity].name.c_str(),
                 p.dist);
        return true;
    }

    // ─────────────────────────────────────────────────────────
    //  AUTO-ASSIGN — finds nearest available rider, assigns order
    // ─────────────────────────────────────────────────────────
    bool autoAssign(int orderId) {
        // Find the order
        Order* ord = getOrder(orderId);
        if (!ord || ord->status != OrderStatus::PENDING) {
            snprintf(statusMsg, sizeof(statusMsg),
                     "Order #%d is not pending.", orderId);
            return false;
        }

        // Find nearest available rider (by shortest path to fromCity)
        Rider*  bestRider = nullptr;
        int     bestDist  = INF;
        Path    bestPickupPath;

        for (LLNode<Rider>* n = riderList.head; n; n = n->next) {
            Rider& r = n->data;
            if (r.status != RiderStatus::AVAILABLE) continue;

            Path pickup = graph.dijkstra(r.city, ord->fromCity);
            if (pickup.valid && pickup.dist < bestDist) {
                bestDist       = pickup.dist;
                bestRider      = &n->data;
                bestPickupPath = pickup;
            }
        }

        if (!bestRider) {
            snprintf(statusMsg, sizeof(statusMsg),
                     "No available riders for Order #%d!", orderId);
            return false;
        }

        // Assign
        ord->riderId = bestRider->id;
        ord->status  = OrderStatus::ASSIGNED;

        bestRider->orderId = orderId;
        bestRider->status  = RiderStatus::ON_DELIVERY;
        // Rider goes: currentCity → pickup → delivery
        // For simplicity, set route as pickup path → delivery path
        bestRider->currentRoute = bestPickupPath;
        bestRider->routeStep    = 0;
        advanceRoute(*bestRider, *ord);

        // Highlight the full delivery path
        highlightedPath = ord->route;
        showHighlight   = true;
        selectedOrderId = orderId;

        snprintf(statusMsg, sizeof(statusMsg),
                 "Rider %s (#%d) assigned to Order #%d | Pickup in %d km",
                 bestRider->name.c_str(), bestRider->id,
                 orderId, bestDist);
        return true;
    }

    // ─────────────────────────────────────────────────────────
    //  COMPLETE ORDER — mark done, free rider
    // ─────────────────────────────────────────────────────────
    // Spend the frame's travel budget across road segments, including pickup.
    void updateRiders(float seconds) {
        if (seconds <= 0) return;
        for (auto* node = riderList.head; node; node = node->next) {
            Rider& r = node->data;
            if (r.status != RiderStatus::ON_DELIVERY) continue;
            Order* ord = getOrder(r.orderId);
            if (!ord) continue;

            float remaining = 80.f * seconds;
            while (r.routeStep < r.currentRoute.len) {
                float dx = r.targetX - r.screenX, dy = r.targetY - r.screenY;
                float distance = std::hypot(dx, dy);
                if (distance > remaining) {
                    r.screenX += dx * remaining / distance;
                    r.screenY += dy * remaining / distance;
                    break;
                }
                remaining -= distance;
                r.screenX = r.targetX;
                r.screenY = r.targetY;
                r.city = r.currentRoute.cities[r.routeStep];
                advanceRoute(r, *ord);
            }
        }
    }

    bool completeOrder(int orderId) {
        Order* ord = getOrder(orderId);
        if (!ord || (ord->status != OrderStatus::ASSIGNED &&
                     ord->status != OrderStatus::IN_TRANSIT)) {
            snprintf(statusMsg, sizeof(statusMsg),
                     "Select an active order to complete delivery.");
            return false;
        }
        Rider* r = riderTable.search(ord->riderId);
        if (!r || r->orderId != orderId || r->status != RiderStatus::ON_DELIVERY) {
            snprintf(statusMsg, sizeof(statusMsg), "Order #%d has no active rider.", orderId);
            return false;
        }
        r->city    = ord->toCity;
        r->screenX = graph.cities[r->city].sx;
        r->screenY = graph.cities[r->city].sy;
        r->targetX = r->screenX;
        r->targetY = r->screenY;
        r->status  = RiderStatus::AVAILABLE;
        r->orderId = -1;
        r->currentRoute = Path();
        r->routeStep    = 0;
        ord->status = OrderStatus::COMPLETED;
        if (selectedOrderId == orderId) {
            showHighlight   = false;
            selectedOrderId = -1;
        }
        snprintf(statusMsg, sizeof(statusMsg),
                 "Order #%d completed! Rider %s is now available.",
                 orderId, r->name.c_str());
        return true;
    }

    // ─────────────────────────────────────────────────────────
    //  Select / highlight an order (for GUI click)
    // ─────────────────────────────────────────────────────────
    void selectOrder(int orderId) {
        Order* ord = getOrder(orderId);
        if (!ord) return;
        selectedOrderId = orderId;
        highlightedPath = ord->route;
        showHighlight   = (ord->route.valid);
    }

    void clearHighlight() {
        showHighlight   = false;
        selectedOrderId = -1;
        highlightedPath = Path();
        snprintf(statusMsg, sizeof(statusMsg), "Highlight cleared.");
    }

    // ─────────────────────────────────────────────────────────
    //  SHOW BFS / DFS RESULTS (for the BFS/DFS demo button)
    // ─────────────────────────────────────────────────────────
    void runBFS(int srcCity) {
        if (!graph.validCity(srcCity)) return;
        auto res = graph.bfs(srcCity);
        snprintf(statusMsg, sizeof(statusMsg),
                 "BFS from %s: visited %d cities.",
                 graph.cities[srcCity].name.c_str(),
                 res.orderLen);
    }

    void runDFS(int srcCity) {
        if (!graph.validCity(srcCity)) return;
        auto res = graph.dfs(srcCity);
        snprintf(statusMsg, sizeof(statusMsg),
                 "DFS from %s: visited %d cities. Cycle: %s",
                 graph.cities[srcCity].name.c_str(),
                 res.orderLen,
                 res.hasCycle ? "YES" : "NO");
    }

    // ─────────────────────────────────────────────────────────
    //  Helpers
    // ─────────────────────────────────────────────────────────
    Order* getOrder(int id) {
        for (int i = 0; i < orders.size(); i++)
            if (orders[i].id == id) return &orders[i];
        return nullptr;
    }

    int pendingCount()   const {
        int c = 0;
        for (int i = 0; i < orders.size(); i++)
            if (orders[i].status == OrderStatus::PENDING) c++;
        return c;
    }
    int activeCount()    const {
        int c = 0;
        for (int i = 0; i < orders.size(); i++)
            if (orders[i].status == OrderStatus::ASSIGNED ||
                orders[i].status == OrderStatus::IN_TRANSIT) c++;
        return c;
    }
    int completedCount() const {
        int c = 0;
        for (int i = 0; i < orders.size(); i++)
            if (orders[i].status == OrderStatus::COMPLETED) c++;
        return c;
    }

    int availableRiders() const {
        int c = 0;
        for (LLNode<Rider>* n = riderList.head; n; n = n->next)
            if (n->data.status == RiderStatus::AVAILABLE) c++;
        return c;
    }

private:
    // routeStep points to the next waypoint. At the destination the rider
    // waits for manual confirmation with D before becoming available.
    void advanceRoute(Rider& r, Order& ord) {
        ++r.routeStep;
        if (r.routeStep == r.currentRoute.len && ord.status == OrderStatus::ASSIGNED) {
            ord.status = OrderStatus::IN_TRANSIT;
            r.currentRoute = ord.route;
            r.routeStep = 1; // already at the pickup city
        }
        if (r.routeStep < r.currentRoute.len) {
            const City& next = graph.cities[r.currentRoute.cities[r.routeStep]];
            r.targetX = next.sx;
            r.targetY = next.sy;
        }
    }
};
