import argparse
import subprocess
import numpy as np

parser = argparse.ArgumentParser(description="Ordina i punti dal più facile al più difficile, cioè per numero di iterazioni")
parser.add_argument("--n", type=int, default=10000, help="numero di punti dei dati")
parser.add_argument("--h", type=float, default=1.0, help="bandwidth")
parser.add_argument("--thread", type=int, default=10, help="numero di thread per cui calcolare il carico")
args = parser.parse_args()

file_punti = f"dati/punti_{args.n}.csv"
file_uscita = f"dati/punti_{args.n}_ordinati.csv"

subprocess.run(["./build/meanshift", file_punti, str(args.h), "--solo-parallelo"], check=True)

punti = np.loadtxt(file_punti, delimiter=",", skiprows=1)
iterazioni = np.loadtxt("risultati/iterazioni.csv", skiprows=1)
ordine = np.argsort(iterazioni, kind="stable")
np.savetxt(file_uscita, punti[ordine], delimiter=",", header="x,y", comments="", fmt="%.6f")


def lavoro_in_piu(iterazioni):
    carichi = [blocco.sum() for blocco in np.array_split(iterazioni, args.thread)]
    return (max(carichi) / np.mean(carichi) - 1) * 100


print(f"\nLavoro in più del thread più carico, con static e {args.thread} thread:")
print(f"  punti in ordine casuale: +{lavoro_in_piu(iterazioni):.0f}%")
print(f"  punti ordinati:          +{lavoro_in_piu(iterazioni[ordine]):.0f}%")
print(f"Salvato in {file_uscita}")