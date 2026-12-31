import argparse
import os
import subprocess
import matplotlib.pyplot as plt
import numpy as np
from PIL import Image

parser = argparse.ArgumentParser(description="Divide un'immagine in zone di colore simile con Mean Shift")
parser.add_argument("immagine", help="per esempio dati/immagini/201080.jpg")
parser.add_argument("--h", default="5,10,20,30", help="bandwidth da provare")
parser.add_argument("--lato", type=int, default=150, help="lato più lungo dell'immagine rimpicciolita, in pixel")
parser.add_argument("--versione", default="float", help="sequenziale, parallelo, simd oppure float")
args = parser.parse_args()

nome = os.path.splitext(os.path.basename(args.immagine))[0]
file_punti = f"dati/immagine_{nome}.csv"
file_etichette = f"risultati/etichette_{nome}.csv"

immagine = Image.open(args.immagine).convert("RGB")
immagine.thumbnail((args.lato, args.lato))
pixel = np.array(immagine)
colori = pixel.reshape(-1, 3)
np.savetxt(file_punti, colori, delimiter=",", header="r,g,b", comments="", fmt="%d")
print(f"Immagine di {pixel.shape[1]}x{pixel.shape[0]} pixel, {len(colori)} punti")

bandwidth = args.h.split(",")
figura, riquadri = plt.subplots(1, len(bandwidth) + 1, figsize=(4 * (len(bandwidth) + 1), 4))
riquadri[0].imshow(pixel)
riquadri[0].set_title("originale")

for i in range(len(bandwidth)):
    h = bandwidth[i]
    print(f"\nBandwidth {h}")
    comando = ["./build/meanshift", file_punti, h, file_etichette, f"--solo-{args.versione}"]
    uscita = subprocess.run(comando, capture_output=True, text=True, check=True).stdout
    for riga in uscita.splitlines():
        if riga.startswith(("Tempo", "Iterazioni", "Attenzione", "Cluster")):
            print(riga)

    etichette = np.loadtxt(file_etichette, delimiter=",", skiprows=1)[:, -1].astype(int)
    num_cluster = etichette.max() + 1
    segmentata = np.zeros_like(colori)
    for j in range(num_cluster):
        segmentata[etichette == j] = colori[etichette == j].mean(axis=0)

    riquadri[i + 1].imshow(segmentata.reshape(pixel.shape))
    riquadri[i + 1].set_title(f"h = {h}, {num_cluster} cluster")

for riquadro in riquadri:
    riquadro.axis("off")
plt.tight_layout()
plt.savefig(f"risultati/segmentazione_{nome}.png", dpi=150, bbox_inches="tight")
print(f"\nSalvato in risultati/segmentazione_{nome}.png")
plt.show()