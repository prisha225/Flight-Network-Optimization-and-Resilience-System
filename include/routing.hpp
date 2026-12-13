#pragma once
#include "graph.hpp"
#include <vector>

struct RouteResult {
    bool reachable = false;
    std::vector<int> path;   // airport ids from source to destination
    int flights = 0;         // number of flights (edges) on the path
    double cost = 0.0;       // total ticket price along the path
    int layovers() const { return flights > 0 ? flights - 1 : 0; }
};

enum class Objective { Stops, Cost };

// Fewest flights.  Every edge counts as 1, so BFS is exact.  O(V+E).
RouteResult bfsMinStops(const Graph& g, int src, int dst);

// Cheapest total cost.  Requires every edge cost >= 0.  O(E log V).
RouteResult dijkstraMinCost(const Graph& g, int src, int dst);

// (a) Weighted sum: minimise  cost + lambda * flights.   O(E log V).
RouteResult weightedSumRoute(const Graph& g, int src, int dst, double lambda);

// (b) Lexicographic: minimise `primary` first, break ties with the other.
//     Dijkstra on pair-valued distances.                  O(E log V).
RouteResult lexicographicRoute(const Graph& g, int src, int dst, Objective primary);

// (c) Pareto front of (flights, cost): every route that is not beaten on both
//     objectives at once.  Layered DP over "at most k flights".
//     O(K (V+E)) time, O(K V) memory, where K = maxFlights.
struct ParetoPoint {
    int flights;
    double cost;
    std::vector<int> path;
};
std::vector<ParetoPoint> paretoRoutes(const Graph& g, int src, int dst, int maxFlights);
