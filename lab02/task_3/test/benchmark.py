import csv
import re
import statistics
import subprocess
from pathlib import Path

import matplotlib.pyplot as plt

task = Path(__file__).resolve().parents[1]
threads = [1, 2, 4, 8]
sizes = [50, 100, 150]
runs = 2


def measure(count, grid_size, block_size):
   result = subprocess.run(
      [task/"program", str(count), str(grid_size), str(block_size)],
      stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
      text=True, check=True
   )
   seconds = float(re.search(r"Elapsed time = ([0-9.]+)", result.stderr).group(1))
   iterations = int(re.search(r"Iterations = ([0-9]+)", result.stderr).group(1))
   return seconds, iterations


subprocess.run(["make"], cwd=task, check=True)

measure(1, 50, 10)
rows = []
for grid_size in sizes:
   size_rows = []
   for count in threads:
      values = [measure(count, grid_size, 10) for _ in range(runs)]
      size_rows.append([grid_size, count, statistics.fmean(value[0] for value in values), values[0][1]])
   base = size_rows[0][2]
   for row in size_rows:
      speedup = base/row[2]
      row.extend([speedup, speedup/row[1]])
   rows.extend(size_rows)

with open(Path(__file__).with_name("results.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["grid_size", "threads", "mean_seconds", "speedup", "efficiency", "iterations"])
   for grid_size, count, seconds, iterations, speedup, efficiency in rows:
      writer.writerow([
         grid_size, count, f"{seconds:.6f}", f"{speedup:.2f}",
         f"{efficiency:.3f}", iterations,
      ])

block_rows = []
for block_size in [5, 10, 25]:
   values = [measure(4, 50, block_size)[0] for _ in range(runs)]
   block_rows.append([block_size, statistics.fmean(values)])

with open(Path(__file__).with_name("block_results.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["block_size", "mean_seconds"])
   writer.writerows([[size, f"{seconds:.6f}"] for size, seconds in block_rows])

fig, axes = plt.subplots(1, 3, figsize=(13, 4))
for grid_size in sizes:
   data = [row for row in rows if row[0] == grid_size]
   x = [row[1] for row in data]
   label = f"{grid_size} x {grid_size}"
   axes[0].plot(x, [row[2] for row in data], marker="o", label=label)
   axes[1].plot(x, [row[4] for row in data], marker="o", label=label)
   axes[2].plot(x, [row[5] for row in data], marker="o", label=label)

axes[0].set_title("Время")
axes[0].set_ylabel("Секунды")
axes[1].set_title("Ускорение")
axes[2].set_title("Эффективность")
for ax in axes:
   ax.set_xlabel("Потоки")
   ax.legend()

fig.tight_layout()
fig.savefig(Path(__file__).with_name("performance.png"), dpi=200)
plt.close(fig)

fig, ax = plt.subplots(figsize=(6, 4))
ax.plot([row[0] for row in block_rows], [row[1] for row in block_rows], marker="o")
ax.set_title("Размер блока, 4 потока, сетка 50 x 50")
ax.set_xlabel("Размер блока")
ax.set_ylabel("Секунды")

fig.tight_layout()
fig.savefig(Path(__file__).with_name("input_dependence.png"), dpi=200)
plt.close(fig)
