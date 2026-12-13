#!/usr/bin/env python3
"""Plot benchmark results.   usage: python3 scripts/plot_results.py results.csv

Needs: pip install pandas matplotlib
Writes: speedup_by_size.png, runtime_by_size.png, work_counts.png
"""
import sys
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

path = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
df = pd.read_csv(path)
eps = 1e-6
df["speedup_ff"] = df.ff_ms.clip(lower=eps) / df.dinic_ms.clip(lower=eps)
df["speedup_ek"] = df.ek_ms.clip(lower=eps) / df.dinic_ms.clip(lower=eps)

print("Median speedup (Dinic vs Ford-Fulkerson) by capacity range:")
print(df.groupby("maxcap").speedup_ff.median().round(2).to_string(), "\n")
print("Median speedup (Dinic vs Ford-Fulkerson) by shape (0 = uniform, 1 = hub):")
print(df.groupby("hubs").speedup_ff.median().round(2).to_string(), "\n")

# 1. Speedup distribution per size (log scale, boxplot)
fig, ax = plt.subplots(figsize=(7, 4))
sizes = sorted(df.n.unique())
ax.boxplot([df[df.n == s].speedup_ff for s in sizes], showfliers=False)
ax.set_xticklabels(sizes)
ax.axhline(1.0, color="gray", linestyle="--", linewidth=1)
ax.set_yscale("log")
ax.set_xlabel("vertices V")
ax.set_ylabel("speedup  (FF time / Dinic time)")
ax.set_title("Dinic vs Ford-Fulkerson (DFS)")
fig.tight_layout()
fig.savefig("speedup_by_size.png", dpi=150)

# 2. Median runtime of each algorithm per size
fig, ax = plt.subplots(figsize=(7, 4))
med = df.groupby("n")[["ff_ms", "ek_ms", "dinic_ms"]].median()
med.plot(ax=ax, marker="o", logy=True)
ax.set_xlabel("vertices V")
ax.set_ylabel("median time (ms)")
ax.set_title("Runtime by network size")
fig.tight_layout()
fig.savefig("runtime_by_size.png", dpi=150)

# 3. Work counters
fig, ax = plt.subplots(figsize=(7, 4))
cnt = df.groupby("n")[["ff_aug", "ek_aug", "dinic_phases"]].median()
cnt.plot(ax=ax, marker="o", logy=True)
ax.set_xlabel("vertices V")
ax.set_ylabel("median count")
ax.set_title("Augmentations (FF, EK) and phases (Dinic)")
fig.tight_layout()
fig.savefig("work_counts.png", dpi=150)

print("wrote speedup_by_size.png, runtime_by_size.png, work_counts.png")
