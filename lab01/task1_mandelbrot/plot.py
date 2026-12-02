import csv
import matplotlib.pyplot as plt

x = []
y = []

with open("mandelbrot.csv") as file:
    for point in csv.DictReader(file):
        x.append(float(point["x"]))
        y.append(float(point["y"]))

plt.scatter(x, y, s=1)
plt.axis("equal")
plt.title(f"Множество Мандельброта: {len(x)} точек")
plt.savefig("mandelbrot.png", dpi=300)
plt.show()
