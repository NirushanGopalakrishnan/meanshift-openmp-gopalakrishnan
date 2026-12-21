import argparse
import numpy as np
from sklearn.datasets import make_blobs

parser = argparse.ArgumentParser(description="Genera punti 2D raggruppati attorno a dei centri")
parser.add_argument("--n", type=int, default=10000, help="numero di punti")
parser.add_argument("--gruppi", type=int, default=5, help="numero di gruppi")
parser.add_argument("--dev", type=float, default=1.0, help="dispersione dei punti attorno al centro")
parser.add_argument("--seme", type=int, default=42, help="seme casuale, per avere sempre gli stessi dati")
args = parser.parse_args()

punti, _, centri = make_blobs(
    n_samples=args.n,
    n_features=2,
    centers=args.gruppi,
    cluster_std=args.dev,
    random_state=args.seme,
    return_centers=True,
)

# i centri veri servono dopo per controllare che Mean Shift li ritrovi
np.savetxt(f"dati/punti_{args.n}.csv", punti, delimiter=",", header="x,y", comments="", fmt="%.6f")
np.savetxt(f"dati/centri_{args.n}.csv", centri, delimiter=",", header="x,y", comments="", fmt="%.6f")

print(f"Creati {args.n} punti in {args.gruppi} gruppi")
print("Centri veri:")
for x, y in centri:
    print(f"  ({x:7.3f}, {y:7.3f})")