#include "App.h"
#include "OrderList.h"
#include <cassert>
#include <cstdio>

static void testMap() {
    Graph g;
    buildPakistanMap(g);
    assert(g.numCities == 11 && g.edges.size() == 15);
    assert(g.isConnected() && g.dfs(0).hasCycle);
    assert(g.bfs(0).orderLen == 11 && g.dfs(0).orderLen == 11);
    assert(g.dijkstra(0, 9).dist == 1418);
    // Independent all-pairs reference for all 121 shortest paths.
    int dist[MAX_CITIES][MAX_CITIES]{};
    for (int i = 0; i < g.numCities; ++i)
        for (int j = 0; j < g.numCities; ++j)
            dist[i][j] = i == j ? 0 : g.edgeDist(i, j);
    for (int k = 0; k < g.numCities; ++k)
        for (int i = 0; i < g.numCities; ++i)
            for (int j = 0; j < g.numCities; ++j)
                if (dist[i][j] > dist[i][k] + dist[k][j])
                    dist[i][j] = dist[i][k] + dist[k][j];
    for (int i = 0; i < g.numCities; ++i) {
        for (int j = 0; j < g.numCities; ++j) {
            Path p = g.dijkstra(i, j);
            assert(p.valid && p.len > 0 && p.dist == dist[i][j]);
            assert(p.cities[0] == i && p.cities[p.len - 1] == j);
            int sum = 0;
            for (int k = 1; k < p.len; ++k)
                sum += g.edgeDist(p.cities[k - 1], p.cities[k]);
            assert(sum == p.dist);
        }
    }
}

static void testBounds() {
    Graph g;
    assert(g.bfs(-1).orderLen == 0 && g.dfs(MAX_CITIES).orderLen == 0);
    assert(g.allPaths(0, 1).count == 0 && g.edgeDist(-1, 0) == INF);
    assert(!g.addRoad(0, 1, 2));
    for (int i = 0; i < MAX_CITIES; ++i) assert(g.addCity("Test", i, 0) == i);
    assert(g.addCity("Extra", 0, 0) == -1);
    assert(!g.addRoad(0, 1, -1) && !g.isConnected());
    App app(g);
    assert(!app.addOrder(-1, 1) && !app.addOrder(0, MAX_CITIES));
    assert(!app.addOrder(0, 0) && !app.addOrder(0, 1));
    for (int i = 1; i < MAX_CITIES; ++i) assert(g.addRoad(i-1, i, 1));
    assert(g.dijkstra(0, MAX_CITIES-1).len == MAX_CITIES);
    assert(!g.dfs(0).hasCycle);
}

static void testDelivery() {
    Graph g;
    buildPakistanMap(g);
    App app(g);
    app.initRiders();
    assert(app.addOrder(1, 4));
    assert(!app.completeOrder(1) && app.pendingCount() == 1);
    assert(app.autoAssign(1) && !app.autoAssign(1));
    Rider& r = *app.riderTable.search(1);
    assert(r.orderId == 1 && app.availableRiders() == 4);
    assert(app.getOrder(1)->status == OrderStatus::ASSIGNED);
    app.updateRiders(0.5f);
    assert(r.screenX > g.cities[0].sx && r.screenX < g.cities[1].sx);
    app.updateRiders(0.6f);
    assert(r.city == 1 && app.getOrder(1)->status == OrderStatus::IN_TRANSIT);
    assert(r.targetX == g.cities[2].sx);
    app.updateRiders(10.f);
    assert(r.city == 4 && r.screenY == g.cities[4].sy && app.activeCount() == 1);
    assert(app.completeOrder(1) && !app.completeOrder(1));
    assert(!app.showHighlight && app.availableRiders() == 5 && r.orderId == -1);
    assert(app.addOrder(4, 9) && app.autoAssign(2));
    assert(app.getOrder(2)->status == OrderStatus::IN_TRANSIT);
    assert(app.completeOrder(2) && app.completedCount() == 2);
    for (int i = 3; i <= 8; ++i) {
        assert(app.addOrder(0, 1));
        assert(app.autoAssign(i) == (i <= 7));
    }
    assert(app.pendingCount() == 1 && app.activeCount() == 5);
    assert(app.completeOrder(3) && app.autoAssign(8));
    app.updateRiders(60.f);
    for (int i = 4; i <= 8; ++i) assert(app.completeOrder(i));
    assert(app.availableRiders() == 5);
}

static void testList() {
    OrderList rows;
    rows.scroll(1, 0);
    assert(rows.first == 0 && rows.indexAt(950, 472, 0) == -1);
    assert(rows.indexAt(950, 471, 12) == -1 && rows.indexAt(928, 480, 12) == -1);
    assert(rows.indexAt(950, 472, 12) == 0 && rows.indexAt(950, 518, 12) == 1);
    assert(rows.indexAt(950, 515, 12) == -1 && rows.indexAt(950, 840, 12) == -1);
    rows.scroll(100, 12);
    assert(rows.indexAt(950, 800, 12) == 11);
    rows.scroll(-100, 12);
    assert(rows.first == 0);
}

static void testStorage() {
    MinHeap heap(0);
    for (int i = 100; i >= 0; --i) heap.insert(i, i);
    for (int i = 0; i <= 100; ++i) assert(heap.extractMin().dist == i);
    DynamicArray<int> values;
    for (int i = 0; i < 4; ++i) values.pushBack(i);
    values.pushBack(values[2]);
    assert(values[4] == 2);
}

int main() {
    testMap();
    testBounds();
    testDelivery();
    testList();
    testStorage();
    std::puts("All route, graph, delivery, list and storage tests passed.");
}
