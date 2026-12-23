import argparse
import numpy as np

parser = argparse.ArgumentParser(description="Rifà Mean Shift con numpy e lo confronta con il risultato del programma C++")
parser.add_argument("--n", type=int, default=2000, help="numero di punti dei dati usati")
parser.add_argument("--h", type=float, default=1.0, help="bandwidth, la stessa usata nel C++")
parser.add_argument("--picchi", default="risultati/picchi.csv", help="picchi trovati dal C++")
args = parser.parse_args()

punti = np.loadtxt(f"dati/punti_{args.n}.csv", delimiter=",", skiprows=1)
picchi_cpp = np.loadtxt(args.picchi, delimiter=",", skiprows=1)

# stessi parametri del main.cpp
h = args.h
eps = 1e-5 * h
max_iter = 300

# qui invece di un punto alla volta muoviamo tutti i punti insieme, con operazioni su matrici
x = punti.copy()
attivi = np.ones(len(x), dtype=bool)
for _ in range(max_iter):
    if not attivi.any():
        break
    xa = x[attivi]
    dist2 = ((xa[:, None, :] - punti[None, :, :]) ** 2).sum(axis=2)
    pesi = np.exp(-dist2 / (2 * h * h))
    nuovi = pesi @ punti / pesi.sum(axis=1, keepdims=True)
    spostamento = np.linalg.norm(nuovi - xa, axis=1)
    x[attivi] = nuovi
    indici = np.flatnonzero(attivi)
    attivi[indici[spostamento < eps]] = False

differenza = np.linalg.norm(x - picchi_cpp, axis=1)
print(f"Punti confrontati: {len(x)}")
print(f"Differenza massima tra i picchi numpy e C++: {differenza.max():.2e}")
print(f"Differenza media: {differenza.mean():.2e}")
if differenza.max() < 1e-6:
    print("OK: le due implementazioni danno gli stessi picchi")
else:
    print("ATTENZIONE: le due implementazioni non coincidono")