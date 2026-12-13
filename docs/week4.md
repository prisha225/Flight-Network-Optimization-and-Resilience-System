# Week 4: performance and resilience

The benchmark uses generated networks so the flow algorithms can be compared on the same inputs. A fixed seed makes a run repeatable. Network size, density, shape, and capacity range are varied.

## Run the benchmark

```sh
./build/stress_test --networks 300 --reps 3 --seed 1 --out results.csv
```

Before reporting timing, the program checks that all algorithms return the same flow. It records elapsed time, augmentations for Ford–Fulkerson and Edmonds–Karp, and Dinic phases. Use a Release build and mention the compiler, network count, repetitions, and seed alongside any result. Small runs can be noisy; do not treat one machine's timing as universal.

The plotting script needs pandas and matplotlib:

```sh
python -m pip install pandas matplotlib
python scripts/plot_results.py results.csv
```

## Airport failures

Resilience analysis computes a baseline flow, closes each intermediate airport that carried flow, and recomputes the maximum. A large drop means that airport mattered for this particular source/destination set. The analysis skips terminal airports and airports that carried no flow in the baseline.

```sh
./build/flightnet resilience DEL,BOM JFK --top 5 --data none
```

Try changing the source or destination airports. The ranking can change because resilience depends on which part of the network is being used.
