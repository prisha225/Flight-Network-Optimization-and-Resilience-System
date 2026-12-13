#include "airport_flow.hpp"

AirportFlowModel::AirportFlowModel(const Graph& g, const std::vector<int>& sources,
                                   const std::vector<int>& sinks,
                                   const std::vector<char>& blocked)
    : net_(2 * g.V() + 2), S_(2 * g.V()), T_(2 * g.V() + 1) {
    const int V = g.V();
    airportEdge_.assign(V, -1);

    // Keep tags_ in lock-step with edge creation: edge index e  <->  tags_[e/2].
    for (int v = 0; v < V; ++v) {
        bool shut = !blocked.empty() && blocked[v];
        airportEdge_[v] = net_.addEdge(in(v), out(v), shut ? 0 : g.airportCapacity(v));
        tags_.push_back({Kind::Airport, v, v});
    }
    for (int u = 0; u < V; ++u)
        for (const Edge& e : g.neighbors(u)) {
            net_.addEdge(out(u), in(e.to), e.capacity);
            tags_.push_back({Kind::Route, u, e.to});
        }
    for (int s : sources) {
        net_.addEdge(S_, in(s), Graph::kUnlimited);
        tags_.push_back({Kind::Terminal, s, s});
    }
    for (int t : sinks) {
        net_.addEdge(out(t), T_, Graph::kUnlimited);
        tags_.push_back({Kind::Terminal, t, t});
    }
}

CapacityCut AirportFlowModel::minCut() const {
    // Max-flow min-cut theorem: after max-flow, take everything still reachable
    // from S in the residual graph.  The saturated edges leaving that set are
    // the cheapest way to separate S from T, and their capacities sum to the flow.
    std::vector<bool> reach = net_.reachableFromSource(S_);
    CapacityCut cut;
    for (size_t k = 0; k < tags_.size(); ++k) {
        if (tags_[k].kind == Kind::Terminal) continue;
        int e = static_cast<int>(2 * k);
        if (net_.originalCapacity(e) == 0) continue;
        if (reach[net_.edgeFrom(e)] && !reach[net_.edgeTo(e)]) {
            if (tags_[k].kind == Kind::Airport) cut.airports.push_back(tags_[k].a);
            else cut.routes.push_back({tags_[k].a, tags_[k].b});
        }
    }
    return cut;
}
