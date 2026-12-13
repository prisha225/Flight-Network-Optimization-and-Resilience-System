#pragma once
#include <vector>

struct FlowStats {
    long long augmentations = 0;  // Ford-Fulkerson / Edmonds-Karp: paths pushed
    long long phases = 0;         // Dinic: number of BFS level graphs built
};

// Residual flow network.  Every edge is stored together with its reverse edge
// at indices (2k, 2k+1), so the reverse of edge e is always e ^ 1.
class FlowNetwork {
public:
    static constexpr long long kInf = 1LL << 60;

    explicit FlowNetwork(int n = 0)
        : adj_(n), mark_(n, 0), level_(n, -1), it_(n, 0) {}

    // Adds u -> v with capacity cap (and a 0-capacity reverse edge).
    // Returns the index of the forward edge.
    int addEdge(int u, int v, long long cap);

    int size() const { return static_cast<int>(adj_.size()); }
    int edgeCount() const { return static_cast<int>(to_.size()) / 2; }

    // Restore every residual capacity to its original value (zero flow).
    void reset();

    // Each algorithm resets first, so they can be run back-to-back on the
    // same network and compared.
    long long fordFulkerson(int s, int t, FlowStats* st = nullptr);  // DFS augmenting paths
    long long edmondsKarp(int s, int t, FlowStats* st = nullptr);    // BFS augmenting paths
    long long dinic(int s, int t, FlowStats* st = nullptr);          // level graph + blocking flow

    // ---- inspection (valid after an algorithm has run) ----
    int edgeFrom(int e) const { return to_[e ^ 1]; }
    int edgeTo(int e) const { return to_[e]; }
    long long originalCapacity(int e) const { return orig_[e]; }
    long long flowOn(int e) const { return orig_[e] - cap_[e]; }  // forward edges only
    // Vertices reachable from s through edges with residual capacity > 0.
    // After max-flow this is the source side of a minimum cut.
    std::vector<bool> reachableFromSource(int s) const;

private:
    long long dfsFord(int u, int t, long long f);
    bool bfsLevels(int s, int t);
    long long dfsDinic(int u, int t, long long f);

    std::vector<std::vector<int>> adj_;  // adj_[u] = indices of edges leaving u
    std::vector<int> to_;
    std::vector<long long> cap_;   // residual capacity
    std::vector<long long> orig_;  // original capacity

    std::vector<int> mark_;   // visited stamps for Ford-Fulkerson DFS
    int stamp_ = 0;
    std::vector<int> level_;  // Dinic level graph
    std::vector<int> it_;     // Dinic current-arc pointers
};
