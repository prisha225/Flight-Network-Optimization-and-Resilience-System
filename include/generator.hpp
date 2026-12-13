#pragma once
#include "flow.hpp"
#include <cstdint>
#include <vector>

// Tiny, portable PRNG (SplitMix64).  We avoid <random> distributions because
// their output differs between compilers, which would make results irreproducible.
struct SplitMix64 {
    uint64_t x;
    explicit SplitMix64(uint64_t seed) : x(seed) {}
    uint64_t next() {
        uint64_t z = (x += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    uint64_t below(uint64_t n) { return next() % n; }
};

struct RawEdge { int u, v; long long cap; };

struct SyntheticNetwork {
    int n = 0, s = 0, t = 0;
    std::vector<RawEdge> edges;
};

struct GenParams {
    int n = 100;            // vertices
    int m = 500;            // edges
    long long maxCap = 100; // capacities drawn uniformly from [1, maxCap]
    bool hubs = false;      // true: hub-and-spoke (half of all edge endpoints are hubs)
    uint64_t seed = 1;
};

SyntheticNetwork generateNetwork(const GenParams& p);
FlowNetwork toFlowNetwork(const SyntheticNetwork& net);
