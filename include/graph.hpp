#pragma once
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct Edge {
    int to;              // destination airport id
    double cost;         // ticket price
    long long capacity;  // seats per day on route
};

class Graph {
public:
    static constexpr long long kUnlimited = 1LL << 40;

    // Returns the id of an airport, creating it if it is new.
    int addAirport(const std::string& code) {
        auto it = idOf_.find(code);
        if (it != idOf_.end()) return it->second;
        int id = static_cast<int>(codes_.size());
        idOf_[code] = id;
        codes_.push_back(code);
        adj_.emplace_back();
        airportCap_.push_back(kUnlimited);
        return id;
    }

    // Adds a directed flight from -> to.  Creates airports if needed.
    void addEdge(const std::string& from, const std::string& to, double cost,
                 long long capacity = 0) {
        int u = addAirport(from);
        int v = addAirport(to);
        adj_[u].push_back({v, cost, capacity});
        ++edgeCount_;
    }

    // Max passengers/day an airport can process (default: unlimited).
    void setAirportCapacity(int id, long long cap) { airportCap_.at(id) = cap; }
    long long airportCapacity(int id) const { return airportCap_.at(id); }

    int idOf(const std::string& code) const {
        auto it = idOf_.find(code);
        if (it == idOf_.end()) throw std::out_of_range("unknown airport: " + code);
        return it->second;
    }
    bool has(const std::string& code) const { return idOf_.count(code) > 0; }
    const std::string& codeOf(int id) const { return codes_.at(id); }
    const std::vector<Edge>& neighbors(int u) const { return adj_.at(u); }
    int V() const { return static_cast<int>(codes_.size()); }
    int E() const { return edgeCount_; }

private:
    std::vector<std::vector<Edge>> adj_;
    std::vector<std::string> codes_;
    std::vector<long long> airportCap_;
    std::unordered_map<std::string, int> idOf_;
    int edgeCount_ = 0;
};
