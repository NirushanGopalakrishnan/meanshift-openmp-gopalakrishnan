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
print(f"{'cluster':>7} {'punti':>6} {'media trovata':>20} {'centro vero':>20} {'distanza':>9}")

medie = []
for c in range(num_cluster):
    membri = punti[etichette == c]
    media = membri.mean(axis=0)
    medie.append(media)
    distanze = np.linalg.norm(centri_veri - media, axis=1)
    vicino = distanze.argmin()
    print(f"{c:>7} {len(membri):>6} ({media[0]:8.3f}, {media[1]:8.3f}) "
          f"({centri_veri[vicino][0]:8.3f}, {centri_veri[vicino][1]:8.3f}) {distanze[vicino]:9.3f}")
medie = np.array(medie)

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