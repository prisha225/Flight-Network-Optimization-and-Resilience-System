#include "generator.hpp"
#include <algorithm>

SyntheticNetwork generateNetwork(const GenParams& p) {
    SplitMix64 rng(p.seed);
    SyntheticNetwork net;
    net.n = std::max(p.n, 4);
    net.s = 0;
    net.t = net.n - 1;
    const int n = net.n;
    const int hubCount = std::max(3, n / 20);

    auto cap = [&] { return static_cast<long long>(1 + rng.below(static_cast<uint64_t>(p.maxCap))); };
    auto vertex = [&] {
        if (p.hubs && rng.below(2) == 0) return static_cast<int>(rng.below(hubCount));
        return static_cast<int>(rng.below(n));
    };

    // Guarantee the source and sink are connected to the network (otherwise
    // many instances would have max-flow 0 and tell us nothing).
    const int k = std::max(3, n / 10);
    for (int i = 0; i < k; ++i) {
        int a = 1 + static_cast<int>(rng.below(n - 2));
        int b = 1 + static_cast<int>(rng.below(n - 2));
        net.edges.push_back({net.s, a, cap()});
        net.edges.push_back({b, net.t, cap()});
    }
    while (static_cast<int>(net.edges.size()) < p.m) {
        int u = vertex(), v = vertex();
        if (u == v) v = (v + 1) % n;
        if (!p.hubs && u > v && rng.below(10) < 6) std::swap(u, v);  // bias edges "forward" (s -> t)
        if (v == net.s || u == net.t) continue;                       // nothing useful enters s / leaves t
        net.edges.push_back({u, v, cap()});
    }
    return net;
}

FlowNetwork toFlowNetwork(const SyntheticNetwork& net) {
    FlowNetwork f(net.n);
    for (const RawEdge& e : net.edges) f.addEdge(e.u, e.v, e.cap);
    return f;
}
