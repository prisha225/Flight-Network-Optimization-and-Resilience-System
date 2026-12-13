#include "routing.hpp"
#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace {

constexpr double INF = std::numeric_limits<double>::infinity();

// Walk the parent[] array backwards from dst, then reverse.
std::vector<int> rebuildPath(const std::vector<int>& parent, int dst) {
    std::vector<int> path;
    for (int v = dst; v != -1; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
}

// Ticket cost of a path (cheapest parallel edge between consecutive airports).
double pathCost(const Graph& g, const std::vector<int>& path) {
    double total = 0.0;
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        double best = INF;
        for (const Edge& e : g.neighbors(path[i]))
            if (e.to == path[i + 1]) best = std::min(best, e.cost);
        total += best;
    }
    return total;
}

RouteResult finish(const Graph& g, const std::vector<int>& parent, int dst, bool reached) {
    RouteResult r;
    if (!reached) return r;
    r.reachable = true;
    r.path = rebuildPath(parent, dst);
    r.flights = static_cast<int>(r.path.size()) - 1;
    r.cost = pathCost(g, r.path);
    return r;
}

// Dijkstra where the edge weight is supplied by the caller.
RouteResult dijkstraWith(const Graph& g, int src, int dst,
                         const std::function<double(const Edge&)>& weight) {
    const int n = g.V();
    std::vector<double> dist(n, INF);
    std::vector<int> parent(n, -1);
    std::vector<bool> done(n, false);  // finalised: distance can never improve

    using State = std::pair<double, int>;  // (distance, vertex)
    std::priority_queue<State, std::vector<State>, std::greater<State>> pq;

    dist[src] = 0.0;
    pq.push({0.0, src});
    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (done[u]) continue;  // stale entry (lazy deletion)
        done[u] = true;         // smallest d in the heap is final -- IF weights >= 0
        if (u == dst) break;
        for (const Edge& e : g.neighbors(u)) {
            if (done[e.to]) continue;
            double nd = d + weight(e);
            if (nd < dist[e.to]) {  // relaxation
                dist[e.to] = nd;
                parent[e.to] = u;
                pq.push({nd, e.to});
            }
        }
    }
    return finish(g, parent, dst, dist[dst] != INF);
}

}

RouteResult bfsMinStops(const Graph& g, int src, int dst) {
    const int n = g.V();
    std::vector<int> dist(n, -1);  // -1 doubles as "not visited yet"
    std::vector<int> parent(n, -1);
    std::queue<int> q;

    dist[src] = 0;
    q.push(src);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        if (u == dst) break;  // first time we reach dst is the shortest
        for (const Edge& e : g.neighbors(u)) {
            if (dist[e.to] == -1) {  // each vertex enqueued once -> O(V)
                dist[e.to] = dist[u] + 1;
                parent[e.to] = u;
                q.push(e.to);
            }
        }  // each edge examined once -> O(E)
    }
    return finish(g, parent, dst, dist[dst] != -1);
}

RouteResult dijkstraMinCost(const Graph& g, int src, int dst) {
    return dijkstraWith(g, src, dst, [](const Edge& e) { return e.cost; });
}

RouteResult weightedSumRoute(const Graph& g, int src, int dst, double lambda) {
    // Each flight "costs" its ticket price plus a fixed penalty lambda.
    return dijkstraWith(g, src, dst,
                        [lambda](const Edge& e) { return e.cost + lambda; });
}

RouteResult lexicographicRoute(const Graph& g, int src, int dst, Objective primary) {
    using Label = std::pair<double, double>;  // (primary, secondary); pair< is lexicographic
    const Label INFL{INF, INF};
    const int n = g.V();
    std::vector<Label> dist(n, INFL);
    std::vector<int> parent(n, -1);
    std::vector<bool> done(n, false);

    using State = std::pair<Label, int>;
    std::priority_queue<State, std::vector<State>, std::greater<State>> pq;

    dist[src] = {0.0, 0.0};
    pq.push({dist[src], src});
    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (done[u]) continue;
        done[u] = true;
        if (u == dst) break;
        for (const Edge& e : g.neighbors(u)) {
            if (done[e.to]) continue;
            Label w = (primary == Objective::Stops) ? Label{1.0, e.cost}
                                                    : Label{e.cost, 1.0};
            Label nd{d.first + w.first, d.second + w.second};
            if (nd < dist[e.to]) {
                dist[e.to] = nd;
                parent[e.to] = u;
                pq.push({nd, e.to});
            }
        }
    }
    return finish(g, parent, dst, dist[dst] != INFL);
}

std::vector<ParetoPoint> paretoRoutes(const Graph& g, int src, int dst, int maxFlights) {
    const int n = g.V();
    const int K = std::max(0, maxFlights);
    // best[k][v] = cheapest cost to reach v using AT MOST k flights.
    std::vector<std::vector<double>> best(K + 1, std::vector<double>(n, INF));
    // par[k][v] = predecessor if layer k strictly improved v, else -1 (inherited from k-1).
    std::vector<std::vector<int>> par(K + 1, std::vector<int>(n, -1));
    best[0][src] = 0.0;

    for (int k = 1; k <= K; ++k) {
        best[k] = best[k - 1];  // "at most k" includes "at most k-1"
        for (int u = 0; u < n; ++u) {
            if (best[k - 1][u] == INF) continue;
            for (const Edge& e : g.neighbors(u)) {
                double nd = best[k - 1][u] + e.cost;
                if (nd < best[k][e.to]) {
                    best[k][e.to] = nd;
                    par[k][e.to] = u;
                }
            }
        }
    }

    std::vector<ParetoPoint> front;
    double prev = INF;
    for (int k = 0; k <= K; ++k) {
        if (best[k][dst] < prev) {  // strictly cheaper than any route with fewer flights
            prev = best[k][dst];
            // Reconstruct: walk back through layers.
            std::vector<int> path{dst};
            int v = dst, kk = k;
            while (v != src && kk > 0) {
                if (par[kk][v] == -1) { --kk; continue; }  // inherited from layer kk-1
                v = par[kk][v];
                path.push_back(v);
                --kk;
            }
            std::reverse(path.begin(), path.end());
            front.push_back({k, prev, std::move(path)});
        }
    }
    return front;
}
