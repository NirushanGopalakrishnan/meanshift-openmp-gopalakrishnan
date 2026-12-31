import argparse
import numpy as np

parser = argparse.ArgumentParser(description="Rifà Mean Shift con numpy e lo confronta con il risultato del programma C++")
parser.add_argument("--n", type=int, default=2000, help="numero di punti dei dati usati")
parser.add_argument("--h", type=float, default=1.0, help="bandwidth, la stessa usata nel C++")
parser.add_argument("--picchi", default="risultati/picchi.csv", help="picchi trovati dal C++")
args = parser.parse_args()

punti = np.loadtxt(f"dati/punti_{args.n}.csv", delimiter=",", skiprows=1)
picchi_cpp = np.loadtxt(args.picchi, delimiter=",", skiprows=1)

h = args.h
eps = 1e-5 * h
max_iter = 300

picchi = punti.copy()
for i in range(len(punti)):
    x = punti[i]
    for _ in range(max_iter):
        distanze_quadrate = ((punti - x) ** 2).sum(axis=1)
        pesi = np.exp(-distanze_quadrate / (2 * h * h))
        media = pesi @ punti / pesi.sum()
        spostamento = np.linalg.norm(media - x)
        x = media
        if spostamento < eps:
            break
    picchi[i] = x

differenza = np.linalg.norm(picchi - picchi_cpp, axis=1)
print(f"Punti confrontati: {len(punti)}")
print(f"Differenza massima tra i picchi numpy e C++: {differenza.max():.2e}")
print(f"Differenza media: {differenza.mean():.2e}")
if differenza.max() < 1e-6:
    print("OK: le due implementazioni danno gli stessi picchi")
else:
    print("ATTENZIONE: le due implementazioni non coincidono")