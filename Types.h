#pragma once
/*
 * ================================================================
 *  RouteOptimizer — Ride & Delivery Route Optimizer
 *  Types.h  —  All basic enums and structs
 * ================================================================
 *  DSA Project | Group: Maaz Tariq, Husnain Ali Hyder, Waqas Ur Rehman
 *  Instructor : Dr. Sadiq Amin
 * ================================================================
 */

#include <string>
using std::string;

// ─────────────────────────────────────────────
//  CONSTANTS
// ─────────────────────────────────────────────
static const int MAX_CITIES  = 32;
static const int MAX_RIDERS  = 20;
static const int MAX_ORDERS  = 100;
static const int MAX_PATH    = 32;
static const int INF         = 1e9;

// ─────────────────────────────────────────────
//  ENUMERATIONS
// ─────────────────────────────────────────────
enum class OrderStatus  { PENDING, ASSIGNED, IN_TRANSIT, COMPLETED };
enum class RiderStatus  { AVAILABLE, ON_DELIVERY };
enum class AppMode      { NORMAL, SELECTING_FROM, SELECTING_TO };

// ─────────────────────────────────────────────
//  CITY — a node in the city graph
// ─────────────────────────────────────────────
struct City {
    int    id;
    string name;
    float  sx, sy;    // screen pixel position (for GUI)
};

// ─────────────────────────────────────────────
//  PATH — result of Dijkstra / BFS
// ─────────────────────────────────────────────
struct Path {
    int  cities[MAX_PATH];   // sequence of city IDs
    int  len;                // number of cities in path
    int  dist;               // total distance in km
    bool valid;              // false = no path found

    Path() : len(0), dist(0), valid(false) {
        for (int i = 0; i < MAX_PATH; i++) cities[i] = -1;
    }
};

// ─────────────────────────────────────────────
//  ORDER — a delivery request
// ─────────────────────────────────────────────
struct Order {
    int         id;
    int         fromCity;
    int         toCity;
    OrderStatus status;
    int         riderId;    // -1 = not yet assigned
    int         totalDist;  // km along shortest path
    Path        route;      // the actual path

    Order() : id(-1), fromCity(-1), toCity(-1),
              status(OrderStatus::PENDING),
              riderId(-1), totalDist(0) {}
};

// ─────────────────────────────────────────────
//  RIDER — a delivery agent
// ─────────────────────────────────────────────
struct Rider {
    int         id;
    string      name;
    int         city;       // current city id
    RiderStatus status;
    int         orderId;    // -1 = none

    Path        currentRoute;    // route being followed
    int         routeStep;       // which step of route

    float       screenX, screenY;   // animated position (GUI)
    float       targetX, targetY;   // next position to animate toward

    Rider() : id(-1), city(0),
              status(RiderStatus::AVAILABLE),
              orderId(-1), routeStep(0),
              screenX(0), screenY(0),
              targetX(0), targetY(0) {}
};

// ─────────────────────────────────────────────
//  EDGE INFO — stored in adjacency list
// ─────────────────────────────────────────────
struct EdgeInfo {
    int to;
    int dist;   // km
};
