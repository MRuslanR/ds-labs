import csv

import matplotlib.pyplot as plt


with open("trajectories.csv") as file:
   rows = list(csv.DictReader(file))

names = ["Солнце", "Земля", "Марс"]

for body in range(1, 4):
   x = [float(row[f"x{body}"]) for row in rows]
   y = [float(row[f"y{body}"]) for row in rows]

   if body == 1:
      plt.scatter(x[-1], y[-1], s=150, color="gold",
         edgecolor="orange", label=names[body - 1], zorder=3)
   else:
      plt.plot(x, y, label=names[body - 1])

days = float(rows[-1]["t"])
plt.title(f"Движение планет за {days:g} дней")
plt.xlabel("x, м")
plt.ylabel("y, м")
plt.axis("equal")
plt.grid()
plt.legend()
plt.savefig("trajectories.png", dpi=300)
plt.show()
