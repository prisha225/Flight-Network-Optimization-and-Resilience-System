# Week 3: passenger flow

A route capacity limits passengers on that route. An airport can also have its own throughput limit. The program represents an airport `v` with two nodes and a capacity edge:

```text
v_in -- airport capacity --> v_out
```

A flight from `u` to `v` becomes an edge from `u_out` to `v_in`. This lets the usual max-flow algorithms enforce both route and airport limits.

## The three algorithms

- **Ford–Fulkerson** finds an augmenting path with DFS.
- **Edmonds–Karp** uses BFS to choose a path with the fewest edges.
- **Dinic** builds BFS levels, then sends a blocking flow through those levels.

All use residual edges so earlier flow can be adjusted when a better overall route is found. The test suite compares their answers and checks the minimum-cut result.

## Try it

```sh
./build/flightnet flow DEL,BOM JFK --data none
```

The reported flow is based on the demo's modeled capacities. It is not a count of actual passengers. Flow tests are in `tests/test_flow.cpp`; the airport closure checks are in `tests/test_resilience.cpp`.
