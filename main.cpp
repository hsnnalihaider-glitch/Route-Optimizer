/*
 * ================================================================
 *  RouteOptimizer — Ride & Delivery Route Optimizer
 *  main.cpp  —  Entry Point
 * ================================================================
 *  DSA Project
 *  Instructor : Dr. Sadiq Amin
 *
 *  Build:
 *    Linux : g++ -std=c++17 -O2 main.cpp -o RouteOptimizer \
 *             -lsfml-graphics -lsfml-window -lsfml-system
 *    Windows: g++ -std=c++17 -O2 main.cpp -o RouteOptimizer.exe \
 *             -lsfml-graphics -lsfml-window -lsfml-system
 *
 *  Usage:
 *    N         — Start a new order (click source then destination)
 *    A         — Auto-assign a rider to the first pending order
 *    D         — Mark selected/first active order as completed
 *    C         — Clear highlighted path
 *    B         — Run BFS demo from Karachi
 *    F         — Run DFS demo from Karachi
 *    Esc       — Cancel new-order selection / exit
 *    Scroll    — Scroll through the order list
 *    Click city— Select source/destination during order creation
 *    Click row — Select order and highlight its route
 * ================================================================
 */

#include "GUI.h"

int main() {
    // ── Build the city graph ──────────────────────────────────
    Graph graph;
    buildPakistanMap(graph);

    // ── Create app state ─────────────────────────────────────
    App app(graph);
    app.initRiders();

    snprintf(app.statusMsg, sizeof(app.statusMsg),
             "Welcome! Press [N] to place a new order, "
             "[A] to assign a rider, [D] to complete delivery.");

    // ── Launch GUI ───────────────────────────────────────────
    GUI gui(app);
    if (!gui.fontLoadedForDisplay()) {
        std::fprintf(stderr, "No usable font found. Place a TTF file at fonts/arial.ttf.\n");
        return 1;
    }
    gui.run();

    return 0;
}
