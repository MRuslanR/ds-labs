import random
import sys

num_points = int(sys.argv[1])
random.seed(42)

print(num_points)
for _ in range(num_points):
   print(random.uniform(-1, 1), random.uniform(-1, 1))
