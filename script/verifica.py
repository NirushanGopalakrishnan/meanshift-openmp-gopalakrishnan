import argparse
import numpy as np
import matplotlib.pyplot as plt

parser = argparse.ArgumentParser(description="Confronta i cluster trovati da Mean Shift con i centri veri")
parser.add_argument("--n", type=int, default=10000, help="numero di punti dei dati usati")
parser.add_argument("--etichette", default="risultati/etichette.csv", help="file prodotto dal programma C++")
args = parser.parse_args()

dati = np.loadtxt(args.etichette, delimiter=",", skiprows=1)
punti, etichette = dati[:, :-1], dati[:, -1].astype(int)
centri_veri = np.loadtxt(f"dati/centri_{args.n}.csv", delimiter=",", skiprows=1)

num_cluster = etichette.max() + 1
print(f"Cluster trovati: {num_cluster}, centri veri: {len(centri_veri)}")

medie = np.zeros((num_cluster, 2))
for i in range(num_cluster):
    punti_cluster = punti[etichette == i]
    medie[i] = punti_cluster.mean(axis=0)

    distanze = np.linalg.norm(centri_veri - medie[i], axis=1)
    x, y = centri_veri[distanze.argmin()]
    print(f"cluster {i}: {len(punti_cluster)} punti, media ({medie[i][0]:.3f}, {medie[i][1]:.3f}), "
          f"centro vero ({x:.3f}, {y:.3f}), distanza {distanze.min():.3f}")

plt.figure(figsize=(7, 7))
plt.scatter(punti[:, 0], punti[:, 1], c=etichette, s=2, cmap="tab10", alpha=0.5)
plt.scatter(centri_veri[:, 0], centri_veri[:, 1], s=120, marker="x", color="black", label="centri veri")
plt.scatter(medie[:, 0], medie[:, 1], s=80, facecolors="none", edgecolors="black", label="media dei cluster trovati")
plt.title(f"Mean Shift su {args.n} punti: {num_cluster} cluster")
plt.xlabel("x")
plt.ylabel("y")
plt.legend()
plt.axis("equal")

plt.savefig(f"risultati/cluster_{args.n}.png", dpi=150)
plt.show()