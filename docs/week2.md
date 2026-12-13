# Week 2: route choices

The project has more than one definition of a good route. BFS minimizes the number of flights. Dijkstra minimizes modeled ticket cost. A route that is cheapest may have more flights, so the answer depends on the goal.

## Methods

- **Stops:** BFS treats each route as one step.
- **Cost:** Dijkstra adds the cost on each route.
- **Stops first / cost first:** compare one measure first and use the other to break ties.
- **Balanced:** add a penalty for each flight to the route cost.
- **Pareto:** keep routes that are not beaten on both cost and flight count.

Costs must be non-negative for the Dijkstra-based methods. In this project they are generated as positive sample values.

## Try it

```sh
./build/flightnet route DEL JFK --data none
./build/flightnet route DEL JFK --mode pareto --maxflights 5 --data none
```

Use the demo network to list the routes by hand. Compare the fewest-flight route with the cheapest route. Then change `--lambda` in balanced mode and see whether its chosen path changes.

The route checks are in `tests/test_routing.cpp`.
