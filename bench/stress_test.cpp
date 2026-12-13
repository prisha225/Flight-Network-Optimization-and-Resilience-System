// Stress test: generate many synthetic networks, run all three max-flow
// algorithms on identical inputs, verify they agree, and summarise timings.
//
//   stress_test [--networks 10000] [--reps 3] [--seed 1] [--out results.csv]
//
// Per network we time each algorithm `reps` times and keep the MINIMUM
// (the least noisy estimate of the true cost on a busy machine).
#include "flow.hpp"
#include "generator.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

struct Row {
    int id, n, m;
    long long maxCap;
    bool hubs;
    long long flow;
    double ffMs, ekMs, dinicMs;
    long long ffAug, ekAug, phases;
};

static double ms(std::chrono::steady_clock::duration d) {
    return std::chrono::duration<double, std::milli>(d).count();
}

template <class F>
static double bestOf(int reps, F&& f) {
    double best = 1e300;
    for (int i = 0; i < reps; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        f();
        best = std::min(best, ms(std::chrono::steady_clock::now() - t0));
    }
    return best;
}

static double percentile(std::vector<double> v, double p) {
    std::sort(v.begin(), v.end());
    double idx = p * (v.size() - 1);
    size_t lo = static_cast<size_t>(idx);
    size_t hi = std::min(lo + 1, v.size() - 1);
    return v[lo] + (v[hi] - v[lo]) * (idx - lo);
}

static void summarise(const char* title, const std::vector<double>& speedups,
                      double sumSlow, double sumFast) {
    double logSum = 0;
    for (double s : speedups) logSum += std::log(s);
    int slower = static_cast<int>(std::count_if(speedups.begin(), speedups.end(),
                                                [](double s) { return s < 1.0; }));
    std::cout << std::fixed << std::setprecision(2);
    std::cout << title << "\n"
              << "  median per-network speedup : " << percentile(speedups, 0.5) << "x\n"
              << "  geometric mean             : " << std::exp(logSum / speedups.size()) << "x\n"
              << "  p10 / p90                  : " << percentile(speedups, 0.1) << "x / "
              << percentile(speedups, 0.9) << "x\n"
              << "  min / max                  : " << *std::min_element(speedups.begin(), speedups.end())
              << "x / " << *std::max_element(speedups.begin(), speedups.end()) << "x\n"
              << "  total-time ratio           : " << sumSlow / sumFast << "x\n"
              << "  networks where Dinic lost  : " << slower << " / " << speedups.size() << "\n";
}

int main(int argc, char** argv) {
    int networks = 10000, reps = 3;
    uint64_t seed = 1;
    std::string outPath = "results.csv";
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i];
        if (k == "--networks") networks = std::atoi(argv[i + 1]);
        else if (k == "--reps") reps = std::atoi(argv[i + 1]);
        else if (k == "--seed") seed = std::strtoull(argv[i + 1], nullptr, 10);
        else if (k == "--out") outPath = argv[i + 1];
    }

    static const int sizes[] = {30, 60, 120, 250, 500};
    static const int density[] = {3, 6, 10};
    static const long long caps[] = {10, 100, 1000};

    std::vector<Row> rows;
    rows.reserve(networks);
    auto wall0 = std::chrono::steady_clock::now();

    for (int i = 0; i < networks; ++i) {
        GenParams p;
        p.n = sizes[i % 5];
        p.m = p.n * density[(i / 5) % 3];
        p.hubs = ((i / 15) % 2) == 1;
        p.maxCap = caps[(i / 30) % 3];
        p.seed = seed * 1000003ULL + i;
        SyntheticNetwork net = generateNetwork(p);
        FlowNetwork f = toFlowNetwork(net);

        Row r{i, net.n, static_cast<int>(net.edges.size()), p.maxCap, p.hubs, 0, 0, 0, 0, 0, 0, 0};
        long long a = 0, b = 0, c = 0;
        FlowStats sa, sb, sc;
        r.ffMs = bestOf(reps, [&] { a = f.fordFulkerson(net.s, net.t, &sa); });
        r.ekMs = bestOf(reps, [&] { b = f.edmondsKarp(net.s, net.t, &sb); });
        r.dinicMs = bestOf(reps, [&] { c = f.dinic(net.s, net.t, &sc); });
        if (a != b || b != c) {
            std::cerr << "MISMATCH on network " << i << ": FF=" << a << " EK=" << b << " Dinic=" << c << "\n";
            return 2;
        }
        r.flow = a;
        r.ffAug = sa.augmentations; r.ekAug = sb.augmentations; r.phases = sc.phases;
        rows.push_back(r);
        if ((i + 1) % 1000 == 0) std::cerr << "  ... " << (i + 1) << " networks done\n";
    }

    std::ofstream out(outPath);
    out << "id,n,m,maxcap,hubs,flow,ff_ms,ek_ms,dinic_ms,ff_aug,ek_aug,dinic_phases\n";
    for (const Row& r : rows)
        out << r.id << ',' << r.n << ',' << r.m << ',' << r.maxCap << ',' << r.hubs << ',' << r.flow << ','
            << r.ffMs << ',' << r.ekMs << ',' << r.dinicMs << ',' << r.ffAug << ',' << r.ekAug << ','
            << r.phases << '\n';

    std::vector<double> vsFF, vsEK;
    double sFF = 0, sEK = 0, sD = 0;
    std::map<int, std::vector<double>> bySize;
    long long zeroFlow = 0;
    for (const Row& r : rows) {
        // Guard against timer-resolution zeros.
        double d = std::max(r.dinicMs, 1e-6);
        vsFF.push_back(std::max(r.ffMs, 1e-6) / d);
        vsEK.push_back(std::max(r.ekMs, 1e-6) / d);
        bySize[r.n].push_back(vsFF.back());
        sFF += r.ffMs; sEK += r.ekMs; sD += r.dinicMs;
        zeroFlow += (r.flow == 0);
    }

    std::cout << "\n=== " << networks << " networks, all three algorithms agree on every flow value ===\n";
    std::cout << "(" << zeroFlow << " networks had max-flow 0)   wall time: " << std::fixed << std::setprecision(1)
              << ms(std::chrono::steady_clock::now() - wall0) / 1000.0 << " s\n\n";
    summarise("Dinic vs Ford-Fulkerson (DFS)", vsFF, sFF, sD);
    std::cout << "\n";
    summarise("Dinic vs Edmonds-Karp (BFS)", vsEK, sEK, sD);
    std::cout << "\nMedian Dinic-vs-Ford-Fulkerson speedup by network size (V):\n";
    for (auto& [n, v] : bySize)
        std::cout << "  V=" << std::setw(4) << n << " : " << std::fixed << std::setprecision(2)
                  << percentile(v, 0.5) << "x\n";
    std::cout << "\nresults written to " << outPath << "\n";
}
