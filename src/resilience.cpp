#include "resilience.hpp"
#include "airport_flow.hpp"
#include <algorithm>

ResilienceReport airportFailureAnalysis(const Graph& g, const std::vector<int>& sources,
                                        const std::vector<int>& sinks) {
    ResilienceReport rep;
    AirportFlowModel base(g, sources, sinks);
    rep.baseline = base.net().dinic(base.source(), base.sink());

    std::vector<char> endpoint(g.V(), 0);
    for (int s : sources) endpoint[s] = 1;
    for (int t : sinks) endpoint[t] = 1;

    for (int v = 0; v < g.V(); ++v) {
        if (endpoint[v] || base.throughput(v) == 0) continue;
        std::vector<char> blocked(g.V(), 0);
        blocked[v] = 1;
        AirportFlowModel m(g, sources, sinks, blocked);
        long long f = m.net().dinic(m.source(), m.sink());
        rep.impacts.push_back({v, f, rep.baseline - f});
        ++rep.candidatesTested;
    }
    std::sort(rep.impacts.begin(), rep.impacts.end(),
              [](const AirportImpact& a, const AirportImpact& b) {
                  return a.drop != b.drop ? a.drop > b.drop : a.airport < b.airport;
              });
    return rep;
}
