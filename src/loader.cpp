#include "loader.hpp"
#include <cmath>
#include <fstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

// Splits one CSV line, honouring "quoted, fields" and "" escapes.
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
                else inQuotes = false;
            } else cur += c;
        } else if (c == '"') inQuotes = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    out.push_back(cur);
    return out;
}

// FNV-1a: a stable hash (std::hash differs between platforms).
unsigned long long fnv1a(const std::string& s, unsigned seed) {
    unsigned long long h = 1469598103934665603ULL ^ seed;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

struct Loc { double lat, lon; };

}  // namespace

double haversineKm(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0, rad = 3.14159265358979323846 / 180.0;
    double dlat = (lat2 - lat1) * rad, dlon = (lon2 - lon1) * rad;
    double a = std::sin(dlat / 2) * std::sin(dlat / 2) +
               std::cos(lat1 * rad) * std::cos(lat2 * rad) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2 * R * std::asin(std::sqrt(a));
}

Graph loadOpenFlights(const std::string& airportsPath, const std::string& routesPath,
                      const LoadOptions& opt) {
    std::ifstream af(airportsPath);
    if (!af) throw std::runtime_error("cannot open " + airportsPath);
    std::unordered_map<std::string, Loc> loc;
    std::string line;
    while (std::getline(af, line)) {
        auto f = splitCsv(line);
        if (f.size() < 8 || f[4].size() != 3) continue;  // need a 3-letter IATA code
        try { loc[f[4]] = {std::stod(f[6]), std::stod(f[7])}; } catch (...) { continue; }
    }

    std::ifstream rf(routesPath);
    if (!rf) throw std::runtime_error("cannot open " + routesPath);
    Graph g;
    std::unordered_set<std::string> seen;  // several airlines fly the same pair: keep one edge
    while (std::getline(rf, line)) {
        auto f = splitCsv(line);
        if (f.size() < 5) continue;
        const std::string &s = f[2], &d = f[4];
        if (s == d || !loc.count(s) || !loc.count(d)) continue;
        if (!seen.insert(s + "-" + d).second) continue;
        double km = haversineKm(loc[s].lat, loc[s].lon, loc[d].lat, loc[d].lon);
        // Real fares are not proportional to distance (competition, demand, hub deals),
        // so we scale each route's price by a deterministic factor in [0.5, 1.5].
        double factor = 0.5 + static_cast<double>(fnv1a(s + "$" + d, opt.seed) % 101) / 100.0;
        double cost = std::round((opt.baseFee + opt.perKm * km) * factor);
        long long cap = 50 + static_cast<long long>(fnv1a(s + ">" + d, opt.seed) % 251);
        g.addEdge(s, d, cost, cap);
    }
    for (int v = 0; v < g.V(); ++v) {
        long long extra = static_cast<long long>(fnv1a(g.codeOf(v), opt.seed) % 200);
        g.setAirportCapacity(v, 200 + 80LL * static_cast<long long>(g.neighbors(v).size()) + extra);
    }
    return g;
}

Graph makeDemoNetwork() {
    Graph g;
    auto link = [&](const char* a, const char* b, double cost, long long cap) {
        g.addEdge(a, b, cost, cap);
        g.addEdge(b, a, cost, cap);
    };
    link("DEL", "DXB", 150, 120);  link("BOM", "DXB", 140, 150);
    link("DEL", "BOM", 60, 200);   link("DEL", "LHR", 500, 90);
    link("BOM", "LHR", 520, 80);   link("DXB", "LHR", 220, 150);
    link("LHR", "JFK", 300, 200);  link("DXB", "JFK", 800, 70);
    link("DEL", "JFK", 900, 50);   link("DEL", "SIN", 250, 100);
    link("BOM", "SIN", 260, 90);   link("SIN", "JFK", 750, 40);
    link("DEL", "FRA", 480, 60);   link("FRA", "JFK", 350, 100);
    link("LHR", "FRA", 90, 150);   link("BLR", "DEL", 70, 150);
    link("BLR", "BOM", 55, 120);   link("BLR", "DXB", 160, 100);
    g.setAirportCapacity(g.idOf("DXB"), 200);
    g.setAirportCapacity(g.idOf("LHR"), 220);
    g.setAirportCapacity(g.idOf("FRA"), 120);
    g.setAirportCapacity(g.idOf("SIN"), 120);
    g.setAirportCapacity(g.idOf("JFK"), 400);
    return g;
}
