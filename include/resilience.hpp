#pragma once
#include "graph.hpp"
#include <vector>

struct AirportImpact {
    int airport;
    long long flowAfter;  // max flow if this airport is shut
    long long drop;       // baseline - flowAfter
};

struct ResilienceReport {
    long long baseline = 0;
    int candidatesTested = 0;
    std::vector<AirportImpact> impacts;  // sorted by drop, largest first
};

// For each airport that carries flow in a baseline max-flow, shut it and
// recompute the max-flow.  Airports carrying NO flow are skipped: removing
// them cannot lower the maximum (the same flow is still feasible).
ResilienceReport airportFailureAnalysis(const Graph& g, const std::vector<int>& sources,
                                        const std::vector<int>& sinks);
