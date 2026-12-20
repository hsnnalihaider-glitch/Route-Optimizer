#pragma once
/*
 * ================================================================
 *  Graph.h  —  City Graph with Adjacency List
 * ================================================================
 *  Algorithms implemented:
 *   • Dijkstra's Algorithm  — O((V + E) log V) shortest path
 *   • BFS                   — O(V + E) level-order traversal
 *   • DFS                   — O(V + E) depth-first (recursive)
 *
 *  Data structure: Adjacency list using custom LinkedList<EdgeInfo>
 * ================================================================
 */

#include "DSA.h"
#include <cstring>

class Graph {
public:
    // ─── City storage ───────────────────────────────────────
    City cities[MAX_CITIES];
    int  numCities;

    // ─── Adjacency list ──────────────────────────────────────
    // adjList[i] = linked list of neighbors (city id + distance)
    LinkedList<EdgeInfo> adjList[MAX_CITIES];

    // ─── Edge list (for drawing) ─────────────────────────────
    struct RoadEdge { int from, to, dist; };
    DynamicArray<RoadEdge> edges;

    // ─── Constructor ─────────────────────────────────────────
    Graph() : numCities(0) {}

    // ─── Add a city node ─────────────────────────────────────
    bool validCity(int id) const { return id >= 0 && id < numCities; }

    int addCity(const string& name, float sx, float sy) {
        if (numCities >= MAX_CITIES) return -1;
        int id = numCities++;
        cities[id] = { id, name, sx, sy };
        return id;
    }

    // ─── Add an undirected road (bidirectional edge) ──────────
    bool addRoad(int a, int b, int distKm) {
        if (!validCity(a) || !validCity(b) || a == b || distKm < 0 || distKm >= INF)
            return false;
        adjList[a].pushBack({ b, distKm });
        adjList[b].pushBack({ a, distKm });
        edges.pushBack({ a, b, distKm });
        return true;
    }

    // ─────────────────────────────────────────────────────────
    //  DIJKSTRA'S ALGORITHM
    //  Returns shortest path from src to dest.
    //  Uses custom MinHeap as priority queue.
    // ─────────────────────────────────────────────────────────
    Path dijkstra(int src, int dest) const {
        Path result;
        if (!validCity(src) || !validCity(dest)) return result;

        int dist[MAX_CITIES];
        int prev[MAX_CITIES];
        bool visited[MAX_CITIES];

        for (int i = 0; i < numCities; i++) {
            dist[i]    = INF;
            prev[i]    = -1;
            visited[i] = false;
        }
        dist[src] = 0;

        MinHeap pq;
        pq.insert(0, src);

        while (!pq.isEmpty()) {
            HeapNode top = pq.extractMin();
            int u = top.city;
            if (visited[u]) continue;
            visited[u] = true;

            if (u == dest) break;  // early exit

            // Relax neighbors
            for (LLNode<EdgeInfo>* node = adjList[u].head;
                 node; node = node->next)
            {
                EdgeInfo& e = node->data;
                int v = e.to;
                int w = e.dist;
                if (!visited[v] && dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    prev[v] = u;
                    pq.insert(dist[v], v);
                }
            }
        }

        if (dist[dest] == INF) return result;  // no path

        // Reconstruct path (reverse from dest back to src)
        int tmp[MAX_PATH];
        int len = 0;
        for (int cur = dest; cur != -1; cur = prev[cur]) {
            tmp[len++] = cur;
            if (len >= MAX_PATH) break;
        }
        // Reverse
        result.len  = len;
        result.dist = dist[dest];
        result.valid = true;
        for (int i = 0; i < len; i++)
            result.cities[i] = tmp[len - 1 - i];

        return result;
    }

    // ─────────────────────────────────────────────────────────
    //  BFS — Breadth-First Search from src
    //  Returns visited array and BFS tree (parent array).
    //  Uses custom LinkedList<int> as queue.
    // ─────────────────────────────────────────────────────────
    struct BFSResult {
        bool visited[MAX_CITIES];
        int  parent[MAX_CITIES];
        int  order[MAX_CITIES];   // BFS visit order
        int  orderLen;
    };

    BFSResult bfs(int src) const {
        BFSResult res{};
        for (int i = 0; i < MAX_CITIES; i++) {
            res.visited[i] = false;
            res.parent[i]  = -1;
        }
        res.orderLen = 0;

        if (!validCity(src)) return res;
        LinkedList<int> queue;   // custom LL as queue
        queue.pushBack(src);
        res.visited[src] = true;

        int u;
        while (queue.popFront(u)) {
            res.order[res.orderLen++] = u;

            for (LLNode<EdgeInfo>* node = adjList[u].head;
                 node; node = node->next)
            {
                int v = node->data.to;
                if (!res.visited[v]) {
                    res.visited[v] = true;
                    res.parent[v]  = u;
                    queue.pushBack(v);
                }
            }
        }
        return res;
    }

    // ─────────────────────────────────────────────────────────
    //  DFS — Depth-First Search (recursive)
    //  Returns visited array and DFS tree.
    // ─────────────────────────────────────────────────────────
    struct DFSResult {
        bool visited[MAX_CITIES];
        int  parent[MAX_CITIES];
        int  order[MAX_CITIES];
        int  orderLen;
        bool hasCycle;
    };

    DFSResult dfs(int src) const {
        DFSResult res{};
        for (int i = 0; i < MAX_CITIES; i++) {
            res.visited[i] = false;
            res.parent[i]  = -1;
        }
        res.orderLen = 0;
        res.hasCycle = false;
        if (!validCity(src)) return res;
        dfsHelper(src, -1, res);
        return res;
    }

    // Check if graph is fully connected (all cities reachable from 0)
    bool isConnected() const {
        if (numCities == 0) return true;
        BFSResult r = bfs(0);
        for (int i = 0; i < numCities; i++)
            if (!r.visited[i]) return false;
        return true;
    }

    // Find ALL paths from src to dest (DFS-based, up to maxPaths)
    // Useful for showing alternate routes
    struct AllPaths {
        int paths[8][MAX_PATH];
        int lens[8];
        int dists[8];
        int count;
    };

    AllPaths allPaths(int src, int dest) const {
        AllPaths ap{};
        if (!validCity(src) || !validCity(dest)) return ap;

        bool visited[MAX_CITIES] = {};
        int  curPath[MAX_PATH];
        int  curDist = 0;
        allPathsDFS(src, dest, visited, curPath, 0, curDist, ap);
        return ap;
    }

    // ─────────────────────────────────────────────────────────
    //  NEAREST AVAILABLE RIDER  (using Dijkstra from each rider)
    //  Given a city, find which city in 'candidateCities' is closest.
    //  Returns city ID of nearest candidate, or -1 if none.
    // ─────────────────────────────────────────────────────────
    int nearestCity(int from, const int* candidates, int numCandidates) const {
        if (!candidates) return -1;
        int bestDist = INF, bestCity = -1;
        for (int i = 0; i < numCandidates; i++) {
            Path p = dijkstra(from, candidates[i]);
            if (p.valid && p.dist < bestDist) {
                bestDist = p.dist;
                bestCity = candidates[i];
            }
        }
        return bestCity;
    }

    // Helper: get distance between adjacent cities
    int edgeDist(int a, int b) const {
        if (!validCity(a) || !validCity(b)) return INF;
        for (LLNode<EdgeInfo>* n = adjList[a].head; n; n = n->next)
            if (n->data.to == b) return n->data.dist;
        return INF;
    }

private:
    void dfsHelper(int u, int parentCity, DFSResult& res) const {
        res.visited[u] = true;
        res.order[res.orderLen++] = u;

        for (LLNode<EdgeInfo>* node = adjList[u].head;
             node; node = node->next)
        {
            int v = node->data.to;
            if (!res.visited[v]) {
                res.parent[v] = u;
                dfsHelper(v, u, res);
            } else if (v != parentCity) {
                res.hasCycle = true;
            }
        }
    }

    void allPathsDFS(int cur, int dest,
                     bool visited[], int path[], int pathLen,
                     int dist, AllPaths& ap) const
    {
        if (ap.count >= 8) return;
        visited[cur] = true;
        path[pathLen] = cur;
        pathLen++;

        if (cur == dest) {
            for (int i = 0; i < pathLen; i++)
                ap.paths[ap.count][i] = path[i];
            ap.lens[ap.count]  = pathLen;
            ap.dists[ap.count] = dist;
            ap.count++;
        } else {
            for (LLNode<EdgeInfo>* n = adjList[cur].head;
                 n; n = n->next)
            {
                if (!visited[n->data.to] && n->data.dist < INF - dist)
                    allPathsDFS(n->data.to, dest, visited, path,
                                pathLen, dist + n->data.dist, ap);
            }
        }
        visited[cur] = false;
    }
};

// ─────────────────────────────────────────────────────────────
//  buildPakistanMap — populate the graph with real Pakistani cities
// ─────────────────────────────────────────────────────────────
inline void buildPakistanMap(Graph& g) {
    // City positions are scaled to fit a ~900x700 map area.
    // Approximate geographic placement of major Pakistani cities.
    int KHI = g.addCity("Karachi",     355, 638);
    int HYD = g.addCity("Hyderabad",   430, 598);
    int SKR = g.addCity("Sukkur",      415, 500);
    int QTA = g.addCity("Quetta",      198, 375);
    int MLT = g.addCity("Multan",      548, 378);
    int LHR = g.addCity("Lahore",      672, 285);
    int FSD = g.addCity("Faisalabad",  614, 308);
    int GJR = g.addCity("Gujranwala",  685, 258);
    int SKT = g.addCity("Sialkot",     712, 236);
    int ISB = g.addCity("Islamabad",   608, 200);
    int PSH = g.addCity("Peshawar",    524, 174);

    // Roads (approximate distances in km, based on road distances)
    g.addRoad(KHI, HYD,  165);
    g.addRoad(KHI, QTA,  690);
    g.addRoad(HYD, SKR,  320);
    g.addRoad(SKR, QTA,  470);
    g.addRoad(SKR, MLT,  395);
    g.addRoad(QTA, MLT,  540);
    g.addRoad(MLT, FSD,  275);
    g.addRoad(MLT, ISB,  785);
    g.addRoad(FSD, LHR,  128);
    g.addRoad(FSD, ISB,  263);
    g.addRoad(LHR, GJR,   70);
    g.addRoad(LHR, ISB,  375);
    g.addRoad(GJR, SKT,   60);
    g.addRoad(GJR, ISB,  283);
    g.addRoad(ISB, PSH,  165);
}
