#pragma once
#include "flow.hpp"
#include "graph.hpp"
#include <utility>
#include <vector>

// Result of reading a minimum cut: the bottleneck airports and routes whose
// capacities add up to exactly the max-flow value.
struct CapacityCut {
    std::vector<int> airports;                 // airports whose throughput limit is saturated
    std::vector<std::pair<int, int>> routes;   // (from, to) routes that are saturated
};

// Builds the flow network for a flight graph using NODE SPLITTING:
//
//      airport v   =>   v_in --(airport capacity)--> v_out
//      route u->v  =>   u_out --(route capacity)--> v_in
//      super source S --(inf)--> s_in   for every source airport s
//      t_out --(inf)--> super sink T    for every sink airport t
//
// A node capacity becomes an ordinary edge capacity, so any max-flow
// algorithm applies unchanged.
class AirportFlowModel {
public:
    // `blocked[v] != 0` simulates airport v being shut (its capacity becomes 0).
    AirportFlowModel(const Graph& g, const std::vector<int>& sources,
                     const std::vector<int>& sinks, const std::vector<char>& blocked = {});

    FlowNetwork& net() { return net_; }
    int source() const { return S_; }
    int sink() const { return T_; }

    // Passengers/day flowing through airport v in the last computed flow.
    long long throughput(int airport) const { return net_.flowOn(airportEdge_[airport]); }

    // Minimum cut of the last computed max-flow.
    CapacityCut minCut() const;

    static int in(int v) { return 2 * v; }
    static int out(int v) { return 2 * v + 1; }

private:
    enum class Kind { Airport, Route, Terminal };
    struct Tag { Kind kind; int a, b; };

    FlowNetwork net_;
    int S_, T_;
    std::vector<Tag> tags_;         // tags_[e / 2] describes forward edge e
    std::vector<int> airportEdge_;  // airport -> index of its v_in -> v_out edge
};
