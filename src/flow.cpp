#include "flow.hpp"
#include <algorithm>
#include <queue>

int FlowNetwork::addEdge(int u, int v, long long cap) {
    int idx = static_cast<int>(to_.size());
    to_.push_back(v); cap_.push_back(cap); orig_.push_back(cap);  // forward edge
    adj_[u].push_back(idx);
    to_.push_back(u); cap_.push_back(0);   orig_.push_back(0);    // reverse edge
    adj_[v].push_back(idx + 1);
    return idx;
}

void FlowNetwork::reset() { cap_ = orig_; }

// ------------------------------------------------------- Ford-Fulkerson --
// Find ANY augmenting path with DFS, push its bottleneck, repeat.
// Each search is O(V+E); the number of searches can be as large as the flow
// value itself, so the bound is O(E * maxflow) -- "pseudo-polynomial".
long long FlowNetwork::dfsFord(int u, int t, long long f) {
    if (u == t) return f;
    mark_[u] = stamp_;
    for (int e : adj_[u]) {
        int v = to_[e];
        if (cap_[e] > 0 && mark_[v] != stamp_) {
            long long d = dfsFord(v, t, std::min(f, cap_[e]));
            if (d > 0) {
                cap_[e] -= d;
                cap_[e ^ 1] += d;  // the reverse edge gains what the forward edge lost
                return d;
            }
        }
    }
    return 0;
}

long long FlowNetwork::fordFulkerson(int s, int t, FlowStats* st) {
    reset();
    if (s == t) return 0;
    long long flow = 0;
    if (st) *st = FlowStats{};
    for (;;) {
        ++stamp_;  // O(1) "clear" of the visited array
        long long pushed = dfsFord(s, t, kInf);
        if (pushed == 0) break;
        flow += pushed;
        if (st) ++st->augmentations;
    }
    return flow;
}

// --------------------------------------------------------- Edmonds-Karp --
// Same idea, but always augment along a FEWEST-EDGES path (BFS).
// This alone bounds the number of augmentations by O(VE), so O(V E^2) total,
// independent of the capacity values.
long long FlowNetwork::edmondsKarp(int s, int t, FlowStats* st) {
    reset();
    if (s == t) return 0;
    long long flow = 0;
    if (st) *st = FlowStats{};
    const int n = size();
    std::vector<int> pe(n);  // edge used to reach each vertex
    for (;;) {
        std::fill(pe.begin(), pe.end(), -1);
        std::queue<int> q;
        q.push(s);
        pe[s] = -2;
        while (!q.empty() && pe[t] == -1) {
            int u = q.front();
            q.pop();
            for (int e : adj_[u])
                if (cap_[e] > 0 && pe[to_[e]] == -1) {
                    pe[to_[e]] = e;
                    q.push(to_[e]);
                }
        }
        if (pe[t] == -1) break;
        long long b = kInf;
        for (int v = t; v != s; v = to_[pe[v] ^ 1]) b = std::min(b, cap_[pe[v]]);
        for (int v = t; v != s; v = to_[pe[v] ^ 1]) {
            cap_[pe[v]] -= b;
            cap_[pe[v] ^ 1] += b;
        }
        flow += b;
        if (st) ++st->augmentations;
    }
    return flow;
}

// --------------------------------------------------------------- Dinic --
// Phase = (1) BFS builds a level graph from s;
//         (2) DFS pushes a BLOCKING flow through level-increasing edges only,
//             using current-arc pointers so no edge is retried in a phase.
// The s-t distance strictly increases every phase => at most V-1 phases.
bool FlowNetwork::bfsLevels(int s, int t) {
    std::fill(level_.begin(), level_.end(), -1);
    std::queue<int> q;
    level_[s] = 0;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int e : adj_[u])
            if (cap_[e] > 0 && level_[to_[e]] == -1) {
                level_[to_[e]] = level_[u] + 1;
                q.push(to_[e]);
            }
    }
    return level_[t] != -1;
}

long long FlowNetwork::dfsDinic(int u, int t, long long f) {
    if (u == t) return f;
    long long pushed = 0;
    for (int& i = it_[u]; i < static_cast<int>(adj_[u].size()); ++i) {
        int e = adj_[u][i];
        int v = to_[e];
        if (cap_[e] > 0 && level_[v] == level_[u] + 1) {
            long long d = dfsDinic(v, t, std::min(f - pushed, cap_[e]));
            if (d > 0) {
                cap_[e] -= d;
                cap_[e ^ 1] += d;
                pushed += d;
                if (pushed == f) return pushed;  // keep it_[u]: edge may have spare capacity
            }
        }
    }
    return pushed;
}

long long FlowNetwork::dinic(int s, int t, FlowStats* st) {
    reset();
    if (s == t) return 0;
    long long flow = 0;
    if (st) *st = FlowStats{};
    while (bfsLevels(s, t)) {
        std::fill(it_.begin(), it_.end(), 0);
        while (long long f = dfsDinic(s, t, kInf)) flow += f;
        if (st) ++st->phases;
    }
    return flow;
}

std::vector<bool> FlowNetwork::reachableFromSource(int s) const {
    std::vector<bool> seen(size(), false);
    std::queue<int> q;
    seen[s] = true;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int e : adj_[u])
            if (cap_[e] > 0 && !seen[to_[e]]) {
                seen[to_[e]] = true;
                q.push(to_[e]);
            }
    }
    return seen;
}
