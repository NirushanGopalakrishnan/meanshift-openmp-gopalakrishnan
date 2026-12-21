import argparse
import numpy as np
import matplotlib.pyplot as plt

parser = argparse.ArgumentParser(description="Disegna i punti generati e i loro centri veri")
parser.add_argument("--n", type=int, default=10000, help="numero di punti del file da disegnare")
args = parser.parse_args()

punti = np.loadtxt(f"dati/punti_{args.n}.csv", delimiter=",", skiprows=1)
centri = np.loadtxt(f"dati/centri_{args.n}.csv", delimiter=",", skiprows=1)

plt.figure(figsize=(7, 7))
plt.scatter(punti[:, 0], punti[:, 1], s=2, alpha=0.4, color="gray", label="punti")
plt.scatter(centri[:, 0], centri[:, 1], s=120, marker="x", color="red", label="centri veri")
plt.title(f"{args.n} punti generati")
plt.xlabel("x")
plt.ylabel("y")
plt.legend()
plt.axis("equal")

plt.savefig(f"risultati/punti_{args.n}.png", dpi=150)
plt.show()