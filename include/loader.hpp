#pragma once
#include "graph.hpp"
#include <string>

struct LoadOptions {
    double baseFee = 30.0;   // fixed part of a synthetic ticket price
    double perKm = 0.08;     // price per km (great-circle distance)
    unsigned seed = 42;      // seeds the synthetic capacities
};

// Great-circle distance between two lat/lon points, in km.
double haversineKm(double lat1, double lon1, double lat2, double lon2);

// Loads OpenFlights airports.dat + routes.dat.  OpenFlights has no prices or
// capacities, so we synthesise them deterministically:
//   route cost     = (baseFee + perKm * distance) * factor,  factor in [0.5, 1.5] per route
//   route capacity = 50..300 seats/day (hash of the route and seed)
//   airport cap    = 200 + 80 * outdegree + 0..199  (hubs handle more)
Graph loadOpenFlights(const std::string& airportsPath, const std::string& routesPath,
                      const LoadOptions& opt = LoadOptions());

// A small hand-made network with realistic-looking capacities, for demos/tests.
Graph makeDemoNetwork();
