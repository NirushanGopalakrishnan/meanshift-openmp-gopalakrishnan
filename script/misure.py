import argparse
import csv
import os
import re
import statistics
import subprocess

parser = argparse.ArgumentParser(description="Ripete le misure dei tempi e calcola media, mediana, deviazione standard, minimo e massimo")
parser.add_argument("prova", choices=["thread", "scheduling", "vettorizzazione"], help="cosa far variare")
parser.add_argument("--n", type=int, default=10000, help="numero di punti dei dati")
parser.add_argument("--h", type=float, default=1.0, help="bandwidth")
parser.add_argument("--ripetizioni", type=int, default=5)
parser.add_argument("--thread", default="1,2,4,6,8,10", help="numeri di thread da provare")
parser.add_argument("--macchina", default="mac", help="nome del computer, finisce nel nome del file")
parser.add_argument("--ordinati", action="store_true", help="usa i punti ordinati da ordina_punti.py")
args = parser.parse_args()

suffisso = "_ordinati" if args.ordinati else ""

SCHEDULING = ["static", "static,1", "static,16", "dynamic,1", "dynamic,16", "dynamic,256", "dynamic,1000", "guided"]
numeri_thread = [int(t) for t in args.thread.split(",")]


def lancia(versione, thread, scheduling):
    ambiente = dict(os.environ, OMP_NUM_THREADS=str(thread), OMP_SCHEDULE=scheduling)
    # simd_spento e float_spento sono le stesse versioni compilate senza vettorizzazione
    programma = "meanshift_senza_simd" if versione.endswith("_spento") else "meanshift"
    versione = versione.removesuffix("_spento")
    comando = [f"./build/{programma}", f"dati/punti_{args.n}{suffisso}.csv", str(args.h), f"--solo-{versione}"]
    uscita = subprocess.run(comando, env=ambiente, capture_output=True, text=True, check=True).stdout
    return float(re.search(rf"Tempo {versione}:\s+([\d.]+)", uscita).group(1))


if args.prova == "thread":
    configurazioni = [(v, t, "dynamic,16") for v in ("parallelo", "simd", "float") for t in numeri_thread]
elif args.prova == "vettorizzazione":
    versioni = ("simd_spento", "simd", "float_spento", "float")
    configurazioni = [(v, t, "dynamic,16") for t in (1, max(numeri_thread)) for v in versioni]
else:
    configurazioni = [("parallelo", max(numeri_thread), s) for s in SCHEDULING]

print("Riscaldamento...")
lancia("parallelo", max(numeri_thread), "dynamic,16")

# un giro completo alla volta: se il computer rallenta, il rallentamento tocca tutte le configurazioni
tempi_seq = []
tempi = {c: [] for c in configurazioni}
for giro in range(args.ripetizioni):
    print(f"Giro {giro + 1} di {args.ripetizioni}")
    tempi_seq.append(lancia("sequenziale", max(numeri_thread), "dynamic,16"))
    for c in configurazioni:
        tempi[c].append(lancia(*c))

nome_file = f"risultati/misure_{args.prova}{suffisso}_{args.macchina}.csv"
media_seq = statistics.mean(tempi_seq)

print(f"\n{'versione':>12} {'thread':>6} {'scheduling':>12} {'media':>8} {'mediana':>8} {'dev.std':>8} {'min':>8} {'max':>8} {'speedup':>8}")
with open(nome_file, "w", newline="") as f:
    tabella = csv.writer(f)
    tabella.writerow(["punti", "versione", "thread", "scheduling", "media", "mediana", "dev_std", "min", "max", "speedup"])
    righe = [("sequenziale", 1, "-", tempi_seq)] + [(*c, tempi[c]) for c in configurazioni]
    for versione, thread, scheduling, valori in righe:
        media = statistics.mean(valori)
        mediana = statistics.median(valori)
        dev = statistics.stdev(valori) if len(valori) > 1 else 0.0
        speedup = media_seq / media
        print(f"{versione:>12} {thread:>6} {scheduling:>12} {media:8.3f} {mediana:8.3f} {dev:8.3f} {min(valori):8.3f} {max(valori):8.3f} {speedup:8.2f}")
        tabella.writerow([args.n, versione, thread, scheduling, f"{media:.4f}", f"{mediana:.4f}", f"{dev:.4f}", min(valori), max(valori), f"{speedup:.3f}"])

print(f"\nSalvato in {nome_file}")