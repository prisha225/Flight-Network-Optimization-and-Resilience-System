#include "check.hpp"
#include "routing.hpp"
#include <string>

static std::string show(const Graph& g, const std::vector<int>& p) {
    std::string s;
    for (size_t i = 0; i < p.size(); ++i) s += (i ? ">" : "") + g.codeOf(p[i]);
    return s;
}

// ---- Week 1 ---------------------------------------------------------------
static void week1() {
    Graph g;
    g.addEdge("DEL", "JFK", 900);
    g.addEdge("DEL", "DXB", 150);
    g.addEdge("DXB", "LHR", 200);
    g.addEdge("LHR", "JFK", 300);
    g.addEdge("DEL", "BOM", 100);
    g.addEdge("BOM", "DXB", 100);
    g.addEdge("SIN", "DEL", 400);
    int DEL = g.idOf("DEL"), JFK = g.idOf("JFK"), SIN = g.idOf("SIN");

    RouteResult fewest = bfsMinStops(g, DEL, JFK);
    RouteResult cheapest = dijkstraMinCost(g, DEL, JFK);
    CHECK(fewest.flights == 1 && fewest.cost == 900);
    CHECK(cheapest.flights == 3 && cheapest.cost == 650);
    CHECK(show(g, cheapest.path) == "DEL>DXB>LHR>JFK");

    CHECK(!bfsMinStops(g, DEL, SIN).reachable);       // edges are directed
    CHECK(!dijkstraMinCost(g, DEL, SIN).reachable);
    CHECK(bfsMinStops(g, DEL, DEL).flights == 0);
    CHECK(dijkstraMinCost(g, DEL, DEL).cost == 0.0);

    // Known limitation: Dijkstra is WRONG with a negative edge (true answer is 1).
    Graph neg;
    neg.addEdge("A", "B", 2);
    neg.addEdge("A", "C", 3);
    neg.addEdge("C", "B", -2);
    CHECK(dijkstraMinCost(neg, neg.idOf("A"), neg.idOf("B")).cost == 2);
}

// ---- Week 2 ---------------------------------------------------------------
// A -> D has four kinds of routes:
//   1 flight : 1000
//   2 flights: 600   (A-B-D)       and 2-flight 700 (A-X-D) that is dominated
//   3 flights: 300   (A-C-E-D)
//   4 flights: 300   (A-F-G-H-D)   ties the 3-flight route, so it is NOT Pareto-optimal
static Graph paretoGraph() {
    Graph g;
    g.addEdge("A", "D", 1000);
    g.addEdge("A", "B", 100);  g.addEdge("B", "D", 500);
    g.addEdge("A", "X", 400);  g.addEdge("X", "D", 300);
    g.addEdge("A", "C", 100);  g.addEdge("C", "E", 100);  g.addEdge("E", "D", 100);
    g.addEdge("A", "F", 75);   g.addEdge("F", "G", 75);
    g.addEdge("G", "H", 75);   g.addEdge("H", "D", 75);
    return g;
}

static void week2() {
    Graph g = paretoGraph();
    int A = g.idOf("A"), D = g.idOf("D");

    // Lexicographic
    RouteResult sf = lexicographicRoute(g, A, D, Objective::Stops);
    CHECK(sf.flights == 1 && sf.cost == 1000);
    RouteResult cf = lexicographicRoute(g, A, D, Objective::Cost);
    CHECK(cf.cost == 300 && cf.flights == 3);  // tie on cost -> fewer flights wins

    // Weighted sum: lambda is the "price of one extra flight".
    CHECK(weightedSumRoute(g, A, D, 0).cost == 300);      // lambda 0 == pure cost
    CHECK(weightedSumRoute(g, A, D, 100).flights == 3);
    CHECK(weightedSumRoute(g, A, D, 350).flights == 2);   // 600+700=1300 < 1350 (others)
    CHECK(weightedSumRoute(g, A, D, 500).flights == 1);

    // Pareto front
    auto front = paretoRoutes(g, A, D, 6);
    CHECK(front.size() == 3);
    CHECK(front[0].flights == 1 && front[0].cost == 1000);
    CHECK(front[1].flights == 2 && front[1].cost == 600);
    CHECK(front[2].flights == 3 && front[2].cost == 300);
    CHECK(show(g, front[1].path) == "A>B>D");
    CHECK(show(g, front[2].path) == "A>C>E>D");

    // maxFlights cuts the front off.
    CHECK(paretoRoutes(g, A, D, 2).size() == 2);
    // Unreachable destination -> empty front.
    Graph h; h.addEdge("P", "Q", 1); h.addAirport("R");
    CHECK(paretoRoutes(h, h.idOf("P"), h.idOf("R"), 5).empty());

    // Every Pareto point must agree with the single-objective answers at its ends.
    CHECK(front.front().cost == bfsMinStops(g, A, D).cost);
    CHECK(front.back().cost == dijkstraMinCost(g, A, D).cost);
}

int main() {
    week1();
    week2();
    std::cout << "test_routing: all checks passed\n";
}
