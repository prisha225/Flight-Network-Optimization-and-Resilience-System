#include "airport_flow.hpp"
#include "check.hpp"
#include "flow.hpp"
#include "generator.hpp"

// CLRS textbook network (Introduction to Algorithms, Fig. 26.1): max flow = 23.
static FlowNetwork clrs() {
    FlowNetwork f(6);  // s=0, v1=1, v2=2, v3=3, v4=4, t=5
    f.addEdge(0, 1, 16); f.addEdge(0, 2, 13);
    f.addEdge(1, 3, 12); f.addEdge(2, 1, 4);
    f.addEdge(2, 4, 14); f.addEdge(3, 2, 9);
    f.addEdge(3, 5, 20); f.addEdge(4, 3, 7);
    f.addEdge(4, 5, 4);
    return f;
}

static void textbook() {
    FlowNetwork f = clrs();
    CHECK(f.fordFulkerson(0, 5) == 23);
    CHECK(f.edmondsKarp(0, 5) == 23);
    CHECK(f.dinic(0, 5) == 23);
    CHECK(f.dinic(0, 5) == 23);          // re-running must give the same answer (reset works)
    CHECK(f.fordFulkerson(0, 0) == 0);   // s == t
    FlowNetwork g(3);
    g.addEdge(0, 1, 5);
    CHECK(g.dinic(0, 2) == 0);           // sink unreachable
}

// Differential testing: the simple algorithm is the oracle for the fast one.
static void randomAgreement() {
    for (int i = 0; i < 600; ++i) {
        GenParams p;
        p.n = 6 + i % 40;
        p.m = p.n * (2 + i % 5);
        p.maxCap = (i % 3 == 0) ? 5 : 100;
        p.hubs = (i % 2 == 1);
        p.seed = 1000 + i;
        FlowNetwork f = toFlowNetwork(generateNetwork(p));
        long long a = f.fordFulkerson(0, p.n - 1);
        long long b = f.edmondsKarp(0, p.n - 1);
        long long c = f.dinic(0, p.n - 1);
        CHECK(a == b && b == c);
    }
}

// Flow conservation + capacity constraints on a Dinic result.
static void validFlow() {
    GenParams p; p.n = 60; p.m = 300; p.maxCap = 50; p.seed = 7;
    SyntheticNetwork net = generateNetwork(p);
    FlowNetwork f = toFlowNetwork(net);
    long long value = f.dinic(net.s, net.t);
    std::vector<long long> balance(net.n, 0);
    for (int e = 0; e < f.edgeCount() * 2; e += 2) {
        long long fl = f.flowOn(e);
        CHECK(fl >= 0 && fl <= f.originalCapacity(e));
        balance[f.edgeFrom(e)] -= fl;
        balance[f.edgeTo(e)] += fl;
    }
    for (int v = 0; v < net.n; ++v) {
        if (v == net.s) CHECK(balance[v] == -value);
        else if (v == net.t) CHECK(balance[v] == value);
        else CHECK(balance[v] == 0);
    }
}

// Min-cut capacity must equal max-flow (the theorem, checked on random graphs).
static void minCutEqualsFlow() {
    for (int i = 0; i < 50; ++i) {
        GenParams p; p.n = 20 + i; p.m = p.n * 4; p.maxCap = 30; p.seed = 500 + i;
        SyntheticNetwork net = generateNetwork(p);
        FlowNetwork f = toFlowNetwork(net);
        long long value = f.dinic(net.s, net.t);
        auto reach = f.reachableFromSource(net.s);
        CHECK(reach[net.s] && !reach[net.t]);
        long long cutCap = 0;
        for (int e = 0; e < f.edgeCount() * 2; e += 2)
            if (reach[f.edgeFrom(e)] && !reach[f.edgeTo(e)]) cutCap += f.originalCapacity(e);
        CHECK(cutCap == value);
    }
}

// ---- Airport capacity model --------------------------------------------------
static void nodeSplitting() {
    // A --200--> H --200--> B, but hub H can only process 100/day.
    Graph g;
    g.addEdge("A", "H", 1, 200);
    g.addEdge("H", "B", 1, 200);
    g.setAirportCapacity(g.idOf("H"), 100);
    AirportFlowModel m(g, {g.idOf("A")}, {g.idOf("B")});
    CHECK(m.net().dinic(m.source(), m.sink()) == 100);  // bottleneck is the AIRPORT, not a route
    CapacityCut cut = m.minCut();
    CHECK(cut.airports.size() == 1 && cut.airports[0] == g.idOf("H"));
    CHECK(cut.routes.empty());
    CHECK(m.throughput(g.idOf("H")) == 100);

    // Now widen the hub: the routes (200) become the bottleneck.
    g.setAirportCapacity(g.idOf("H"), 1000);
    AirportFlowModel m2(g, {g.idOf("A")}, {g.idOf("B")});
    CHECK(m2.net().dinic(m2.source(), m2.sink()) == 200);
    CapacityCut cut2 = m2.minCut();
    CHECK(cut2.airports.empty() && !cut2.routes.empty());

    // Multiple sources and sinks.
    Graph h;
    h.addEdge("S1", "M", 1, 60);  h.addEdge("S2", "M", 1, 70);
    h.addEdge("M", "T1", 1, 50);  h.addEdge("M", "T2", 1, 50);
    AirportFlowModel m3(h, {h.idOf("S1"), h.idOf("S2")}, {h.idOf("T1"), h.idOf("T2")});
    CHECK(m3.net().dinic(m3.source(), m3.sink()) == 100);
    CHECK(m3.net().fordFulkerson(m3.source(), m3.sink()) == 100);
}

int main() {
    textbook();
    randomAgreement();
    validFlow();
    minCutEqualsFlow();
    nodeSplitting();
    std::cout << "test_flow: all checks passed\n";
}
