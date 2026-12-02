import csv
import random
import re
import statistics
import subprocess
import tempfile
from pathlib import Path

import matplotlib.pyplot as plt

task = Path(__file__).resolve().parents[1]
threads = [1, 2, 4, 8]
sizes = [100_000, 500_000, 1_000_000]
runs = 3


def create_input(file, num_points):
   print(num_points, file=file)
   random.seed(42)
   for _ in range(num_points):
      print(random.random(), random.random(), file=file)


def measure(file, count):
   file.seek(0)
   result = subprocess.run(
      [task/"program", str(count)], stdin=file,
      stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
      text=True, check=True
   )
   sort_time = float(re.search(r"Sort time = ([0-9.]+)", result.stderr).group(1))
   hull_time = float(re.search(r"Hull time = ([0-9.]+)", result.stderr).group(1))
   return sort_time, hull_time


subprocess.run(["make"], cwd=task, check=True)
rows = []

for num_points in sizes:
   with tempfile.NamedTemporaryFile(mode="w+") as input_file:
      create_input(input_file, num_points)

      size_rows = []
      for count in threads:
         measure(input_file, count)
         values = [measure(input_file, count) for _ in range(runs)]
         size_rows.append([
            num_points,
            count,
            statistics.fmean(value[0] for value in values),
            statistics.fmean(value[1] for value in values),
         ])

      base = size_rows[0][3]
      for row in size_rows:
         speedup = base/row[3]
         row.extend([speedup, speedup/row[1]])
      rows.extend(size_rows)

with open(Path(__file__).with_name("results.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow([
      "num_points", "threads", "mean_sort_seconds", "mean_hull_seconds",
      "hull_speedup", "hull_efficiency",
   ])
   for num_points, count, sort_time, hull_time, speedup, efficiency in rows:
      writer.writerow([
         num_points, count, f"{sort_time:.6f}", f"{hull_time:.6f}",
         f"{speedup:.2f}", f"{efficiency:.2f}",
      ])

fig, axes = plt.subplots(1, 3, figsize=(13, 4))
for count in threads:
   data = [row for row in rows if row[1] == count]
   axes[0].plot([row[0] for row in data], [row[3] for row in data], marker="o", label=f"{count} пот.")

for num_points in sizes:
   data = [row for row in rows if row[0] == num_points]
   x = [row[1] for row in data]
   label = f"N = {num_points:,}".replace(",", " ")
   axes[1].plot(x, [row[4] for row in data], marker="o", label=label)
   axes[2].plot(x, [row[5] for row in data], marker="o", label=label)

axes[0].set_title("Время оболочки")
axes[0].set_ylabel("Секунды")
axes[0].set_xlabel("Количество точек N")
axes[0].set_xscale("log")
axes[1].set_title("Ускорение")
axes[2].set_title("Эффективность")
axes[2].set_ylim(0, 1.05)
for ax in axes[1:]:
   ax.set_xlabel("Потоки")
for ax in axes:
   ax.legend()

fig.tight_layout()
fig.savefig(Path(__file__).with_name("performance.png"), dpi=200)
plt.close(fig)
