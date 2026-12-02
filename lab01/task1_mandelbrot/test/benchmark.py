import csv
import re
import statistics
import subprocess
import tempfile
from pathlib import Path

task = Path(__file__).resolve().parents[1]
threads = [1, 2, 4, 8]
runs = 10


def measure(count, directory):
   output = subprocess.run(
      [task/"program", str(count), "200000"], cwd=directory,
      text=True, capture_output=True, check=True
   ).stdout
   return float(re.search(r"Elapsed time = ([0-9.e+-]+)", output).group(1))


subprocess.run(["make"], cwd=task, check=True)
rows = []
with tempfile.TemporaryDirectory() as directory:
   for count in threads:
      measure(count, directory)
      times = [measure(count, directory) for _ in range(runs)]
      rows.append([count, statistics.fmean(times)])

base = rows[0][1]
with open(Path(__file__).with_name("results.csv"), "w", newline="") as file:
   writer = csv.writer(file)
   writer.writerow(["threads", "mean_seconds", "speedup"])
   for count, seconds in rows:
      writer.writerow([count, f"{seconds:.4f}", f"{base/seconds:.2f}"])
