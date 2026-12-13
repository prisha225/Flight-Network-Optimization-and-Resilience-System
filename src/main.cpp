#include "airport_flow.hpp"
#include "loader.hpp"
#include "resilience.hpp"
#include "routing.hpp"
#include <chrono>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

struct Args {
    std::vector<std::string> pos;
    std::map<std::string, std::string> opt;
    std::string get(const std::string& k, const std::string& def) const {
        auto it = opt.find(k);
        return it == opt.end() ? def : it->second;
    }
};

static Args parseArgs(int argc, char** argv, int from) {
    Args a;
    for (int i = from; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--", 0) == 0 && i + 1 < argc) a.opt[s.substr(2)] = argv[++i];
        else a.pos.push_back(s);
    }
    return a;
}

static std::vector<int> idsOf(const Graph& g, const std::string& csv) {
    std::vector<int> ids;
    std::stringstream ss(csv);
    std::string tok;
    while (std::getline(ss, tok, ',')) ids.push_back(g.idOf(tok));
    return ids;
}

static std::string pathStr(const Graph& g, const std::vector<int>& p) {
    std::string s;
    for (size_t i = 0; i < p.size(); ++i) s += (i ? " -> " : "") + g.codeOf(p[i]);
    return s;
}

static void printRoute(const Graph& g, const std::string& label, const RouteResult& r) {
    std::cout << std::left << std::setw(26) << label;
    if (!r.reachable) { std::cout << "no route\n"; return; }
    std::cout << pathStr(g, r.path) << "   [flights=" << r.flights << ", cost=" << r.cost << "]\n";
}

static Graph loadGraph(const Args& a) {
    std::string dir = a.get("data", "data");
    std::string ap = dir + "/airports.dat", rt = dir + "/routes.dat";
    if (std::ifstream(ap) && std::ifstream(rt)) {
        Graph g = loadOpenFlights(ap, rt);
        std::cerr << "[loaded OpenFlights: " << g.V() << " airports, " << g.E() << " routes]\n";
        return g;
    }
    std::cerr << "[no OpenFlights data in '" << dir << "' -- using the built-in demo network]\n";
    return makeDemoNetwork();
}

static int cmdRoute(const Args& a) {
    if (a.pos.size() < 2) { std::cerr << "usage: flightnet route SRC DST [--mode ...]\n"; return 1; }
    Graph g = loadGraph(a);
    int s = g.idOf(a.pos[0]), t = g.idOf(a.pos[1]);
    std::string mode = a.get("mode", "all");
    double lambda = std::stod(a.get("lambda", "100"));
    int maxFlights = std::stoi(a.get("maxflights", "6"));
    bool all = mode == "all";

    if (all || mode == "stops")      printRoute(g, "fewest flights (BFS)", bfsMinStops(g, s, t));
    if (all || mode == "cost")       printRoute(g, "cheapest (Dijkstra)", dijkstraMinCost(g, s, t));
    if (all || mode == "stopsfirst") printRoute(g, "stops, then cost", lexicographicRoute(g, s, t, Objective::Stops));
    if (all || mode == "costfirst")  printRoute(g, "cost, then stops", lexicographicRoute(g, s, t, Objective::Cost));
    if (all || mode == "balanced")
        printRoute(g, "cost + " + std::to_string(static_cast<int>(lambda)) + "/flight",
                   weightedSumRoute(g, s, t, lambda));
    if (all || mode == "pareto") {
        auto front = paretoRoutes(g, s, t, maxFlights);
        std::cout << "Pareto front (flights vs cost), up to " << maxFlights << " flights:\n";
        if (front.empty()) std::cout << "  none\n";
        for (const auto& p : front)
            std::cout << "  " << p.flights << " flight(s), cost " << p.cost << " : " << pathStr(g, p.path) << "\n";
    }
    return 0;
}

static double timeMs(const std::function<void()>& f) {
    auto t0 = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

static int cmdFlow(const Args& a) {
    if (a.pos.size() < 2) { std::cerr << "usage: flightnet flow SRC[,SRC] DST[,DST]\n"; return 1; }
    Graph g = loadGraph(a);
    auto src = idsOf(g, a.pos[0]), dst = idsOf(g, a.pos[1]);
    AirportFlowModel m(g, src, dst);
    FlowNetwork& net = m.net();
    std::cout << "flow network: " << net.size() << " nodes, " << net.edgeCount() << " edges\n";

    long long f1 = 0, f2 = 0, f3 = 0;
    FlowStats s1, s2, s3;
    double t1 = timeMs([&] { f1 = net.fordFulkerson(m.source(), m.sink(), &s1); });
    double t2 = timeMs([&] { f2 = net.edmondsKarp(m.source(), m.sink(), &s2); });
    double t3 = timeMs([&] { f3 = net.dinic(m.source(), m.sink(), &s3); });  // leaves Dinic's flow in place
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Ford-Fulkerson (DFS): " << f1 << " pax/day  " << t1 << " ms  " << s1.augmentations << " augmentations\n";
    std::cout << "Edmonds-Karp  (BFS): " << f2 << " pax/day  " << t2 << " ms  " << s2.augmentations << " augmentations\n";
    std::cout << "Dinic              : " << f3 << " pax/day  " << t3 << " ms  " << s3.phases << " phases\n";
    if (f1 != f2 || f2 != f3) { std::cerr << "BUG: algorithms disagree!\n"; return 2; }

    CapacityCut cut = m.minCut();
    std::cout << "\nBottleneck (minimum cut, total capacity = " << f3 << "):\n";
    for (int v : cut.airports) std::cout << "  airport " << g.codeOf(v) << " (capacity " << g.airportCapacity(v) << ")\n";
    for (auto [u, v] : cut.routes) std::cout << "  route   " << g.codeOf(u) << " -> " << g.codeOf(v) << "\n";
    return 0;
}

static int cmdResilience(const Args& a) {
    if (a.pos.size() < 2) { std::cerr << "usage: flightnet resilience SRC[,SRC] DST[,DST] [--top N]\n"; return 1; }
    Graph g = loadGraph(a);
    auto src = idsOf(g, a.pos[0]), dst = idsOf(g, a.pos[1]);
    int top = std::stoi(a.get("top", "10"));
    ResilienceReport r = airportFailureAnalysis(g, src, dst);
    std::cout << "baseline max flow: " << r.baseline << " pax/day  (" << r.candidatesTested
              << " flow-carrying airports tested)\n";
    int zero = 0;
    for (const auto& imp : r.impacts) zero += (imp.drop == 0);
    std::cout << zero << " of them could be shut with NO loss of max-flow (the network reroutes around them)\n\n";
    std::cout << std::left << std::setw(8) << "airport" << std::setw(12) << "flow after"
              << std::setw(8) << "drop" << "drop %\n";
    int shown = 0;
    for (const auto& imp : r.impacts) {
        if (imp.drop == 0 || shown++ >= top) break;
        double pct = r.baseline ? 100.0 * static_cast<double>(imp.drop) / static_cast<double>(r.baseline) : 0.0;
        std::cout << std::setw(8) << g.codeOf(imp.airport) << std::setw(12) << imp.flowAfter
                  << std::setw(8) << imp.drop << std::fixed << std::setprecision(1) << pct << "%\n";
    }
    if (shown == 0) std::cout << "(no single-airport failure reduces the maximum flow)\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: flightnet route|flow|resilience ...  (see src/main.cpp header)\n";
        return 1;
    }
    std::string cmd = argv[1];
    Args a = parseArgs(argc, argv, 2);
    try {
        if (cmd == "route") return cmdRoute(a);
        if (cmd == "flow") return cmdFlow(a);
        if (cmd == "resilience") return cmdResilience(a);
        std::cerr << "unknown command: " << cmd << "\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
    }
    return 1;
}
