import sys
import matplotlib.pyplot as plt


def read_points(filename):
   with open(filename) as file:
      size = int(file.readline())
      return [tuple(map(float, file.readline().split())) for _ in range(size)]


points = read_points(sys.argv[1])
hull = read_points(sys.argv[2])
hull.append(hull[0])

plt.scatter(*zip(*points), s=8)
plt.plot(*zip(*hull), color="red")
plt.axis("equal")
plt.title("Выпуклая оболочка")
plt.savefig("hull.png", dpi=300)
