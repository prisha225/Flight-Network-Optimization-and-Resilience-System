#include "check.hpp"
#include "resilience.hpp"

int main() {
    // Two disjoint corridors A->B: via X (100/day) and via Y (40/day), plus an idle airport Z.
    Graph g;
    g.addEdge("A", "X", 1, 100); g.addEdge("X", "B", 1, 100);
    g.addEdge("A", "Y", 1, 40);  g.addEdge("Y", "B", 1, 40);
    g.addEdge("A", "Z", 1, 5);   // Z is a dead end: carries no flow
    int A = g.idOf("A"), B = g.idOf("B"), X = g.idOf("X"), Y = g.idOf("Y");

    ResilienceReport r = airportFailureAnalysis(g, {A}, {B});
    CHECK(r.baseline == 140);
    CHECK(r.candidatesTested == 2);          // X and Y only; Z carries nothing, A/B are endpoints
    CHECK(r.impacts.size() == 2);
    CHECK(r.impacts[0].airport == X && r.impacts[0].drop == 100 && r.impacts[0].flowAfter == 40);
    CHECK(r.impacts[1].airport == Y && r.impacts[1].drop == 40);

    // Redundancy: add a backup corridor and the criticality of X shrinks.
    g.addEdge("A", "W", 1, 100); g.addEdge("W", "B", 1, 100);
    ResilienceReport r2 = airportFailureAnalysis(g, {A}, {B});
    CHECK(r2.baseline == 240);
    for (const auto& imp : r2.impacts) CHECK(imp.drop <= 100);  // no single airport is critical now
    CHECK(r2.impacts[0].drop == 100);  // X and W tie at 100; losing either still leaves 140
    std::cout << "test_resilience: all checks passed\n";
}
