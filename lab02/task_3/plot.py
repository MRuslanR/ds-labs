import sys
import matplotlib.pyplot as plt

with open(sys.argv[1]) as file:
   grid_size = int(file.readline())
   temperature = [list(map(float, file.readline().split())) for _ in range(grid_size)]

plt.imshow(temperature, origin="lower", extent=[0, 1, 0, 1], cmap="hot")
plt.colorbar(label="Температура")
plt.xlabel("x")
plt.ylabel("y")
plt.title("Распределение температуры")
plt.savefig("temperature.png", dpi=300)
