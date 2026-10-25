import csv
import re
import statistics
import subprocess
from pathlib import Path

test = Path(__file__).resolve().parent
task = test.parent
threads = [1, 2, 4, 8]
runs = 10
programs = {"custom": task/"program", "pthread": task/"library"}
workloads = {"99/0.5/0.5": (0.99, 0.005), "90/5/5": (0.90, 0.05),
             "50/25/25": (0.50, 0.25)}


def measure(program, count, data):
   output = subprocess.run(
      [program, str(count)], input=data, text=True,
      capture_output=True, check=True
   ).stdout
   return float(re.search(r"Elapsed time = ([0-9.e+-]+)", output).group(1))


subprocess.run(["make"], cwd=task, check=True)
rows = []
for workload, (search, insert) in workloads.items():
   data = f"10000\n50000\n{search}\n{insert}\n"
   for name, program in programs.items():
      times = []
      for count in threads:
         measure(program, count, data)
         values = [measure(program, count, data) for _ in range(runs)]
         times.append(statistics.fmean(values))
      for count, seconds in zip(threads, times):
         rows.append([workload, name, count, seconds, times[0]/seconds])

with open(test/"results.csv", "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["workload", "implementation", "threads",
                    "mean_seconds", "speedup"])
   for workload, name, count, seconds, speedup in rows:
      writer.writerow([workload, name, count, f"{seconds:.4f}", f"{speedup:.2f}"])
