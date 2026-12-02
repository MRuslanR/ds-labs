import csv
import math
import re
import statistics
import subprocess
from pathlib import Path

import matplotlib.pyplot as plt

task = Path(__file__).resolve().parents[1]
threads = [1, 2, 4, 8]
num_points = 100_000_000
runs = 5


def measure(count, points):
   output = subprocess.run(
      [task/"program", str(count), str(points)],
      text=True, capture_output=True, check=True
   ).stdout
   pi = float(re.search(r"Pi = ([0-9.]+)", output).group(1))
   seconds = float(re.search(r"Elapsed time = ([0-9.]+)", output).group(1))
   return pi, seconds


subprocess.run(["make"], cwd=task, check=True)

rows = []
for count in threads:
   measure(count, num_points)
   times = [measure(count, num_points)[1] for _ in range(runs)]
   rows.append([count, statistics.fmean(times)])

base = rows[0][1]
with open(Path(__file__).with_name("results.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["threads", "mean_seconds", "speedup", "efficiency"])
   for count, seconds in rows:
      speedup = base/seconds
      writer.writerow([count, f"{seconds:.6f}", f"{speedup:.2f}", f"{speedup/count:.2f}"])

sizes = [100_000, 1_000_000, 10_000_000, 100_000_000]
accuracy = []
for size in sizes:
   pi, seconds = measure(1, size)
   accuracy.append([size, pi, abs(pi - math.pi), seconds])

with open(Path(__file__).with_name("accuracy.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["num_points", "pi", "absolute_error", "seconds"])
   writer.writerows(accuracy)

fig, axes = plt.subplots(1, 3, figsize=(13, 4))
x = [row[0] for row in rows]
times = [row[1] for row in rows]
speedups = [base/row[1] for row in rows]
efficiencies = [speedup/count for speedup, count in zip(speedups, x)]

axes[0].plot(x, times, marker="o")
axes[0].set_title("Время")
axes[0].set_xlabel("Потоки")
axes[0].set_ylabel("Секунды")
axes[1].plot(x, speedups, marker="o", label="Получено")
axes[1].plot(x, x, linestyle="--", label="Идеально")
axes[1].set_title("Ускорение")
axes[1].set_xlabel("Потоки")
axes[1].legend()
axes[2].plot(x, efficiencies, marker="o")
axes[2].set_title("Эффективность")
axes[2].set_xlabel("Потоки")
axes[2].set_ylim(0, 1.05)

fig.tight_layout()
fig.savefig(Path(__file__).with_name("performance.png"), dpi=200)
plt.close(fig)

fig, ax = plt.subplots(figsize=(6, 4))
ax.loglog(sizes, [row[2] for row in accuracy], marker="o")
ax.set_title("Точность вычисления π")
ax.set_xlabel("Количество точек")
ax.set_ylabel("Абсолютная ошибка")
ax.grid(True, which="both")
fig.tight_layout()
fig.savefig(Path(__file__).with_name("accuracy.png"), dpi=200)
plt.close(fig)
