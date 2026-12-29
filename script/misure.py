import argparse
import csv
import os
import re
import statistics
import subprocess

parser = argparse.ArgumentParser(description="Ripete le misure dei tempi e calcola media, deviazione standard, minimo e massimo")
parser.add_argument("prova", choices=["thread", "scheduling"], help="cosa far variare")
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


def lancia(thread, scheduling, sequenziale=False):
    ambiente = dict(os.environ, OMP_NUM_THREADS=str(thread), OMP_SCHEDULE=scheduling)
    comando = ["./build/meanshift", f"dati/punti_{args.n}{suffisso}.csv", str(args.h)]
    if not sequenziale:
        comando.append("--solo-parallelo")
    uscita = subprocess.run(comando, env=ambiente, capture_output=True, text=True, check=True).stdout
    tipo = "sequenziale" if sequenziale else "parallelo"
    return float(re.search(rf"Tempo {tipo}:\s+([\d.]+)", uscita).group(1))


if args.prova == "thread":
    configurazioni = [(t, "dynamic,16") for t in numeri_thread]
else:
    configurazioni = [(max(numeri_thread), s) for s in SCHEDULING]

print("Riscaldamento...")
lancia(max(numeri_thread), "dynamic,16")

# un giro completo alla volta: se il computer rallenta, il rallentamento tocca tutte le configurazioni
tempi_seq = []
tempi = {c: [] for c in configurazioni}
for giro in range(args.ripetizioni):
    print(f"Giro {giro + 1} di {args.ripetizioni}")
    tempi_seq.append(lancia(max(numeri_thread), "dynamic,16", sequenziale=True))
    for c in configurazioni:
        tempi[c].append(lancia(*c))

nome_file = f"risultati/misure_{args.prova}{suffisso}_{args.macchina}.csv"
media_seq = statistics.mean(tempi_seq)

print(f"\n{'thread':>6} {'scheduling':>13} {'media':>8} {'dev.std':>8} {'min':>8} {'max':>8} {'speedup':>8}")
with open(nome_file, "w", newline="") as f:
    tabella = csv.writer(f)
    tabella.writerow(["punti", "thread", "scheduling", "media", "dev_std", "min", "max", "speedup"])
    righe = [("seq", "-", tempi_seq)] + [(t, s, tempi[(t, s)]) for t, s in configurazioni]
    for thread, scheduling, valori in righe:
        media = statistics.mean(valori)
        dev = statistics.stdev(valori) if len(valori) > 1 else 0.0
        speedup = media_seq / media
        print(f"{thread:>6} {scheduling:>13} {media:8.3f} {dev:8.3f} {min(valori):8.3f} {max(valori):8.3f} {speedup:8.2f}")
        tabella.writerow([args.n, thread, scheduling, f"{media:.4f}", f"{dev:.4f}", min(valori), max(valori), f"{speedup:.3f}"])

print(f"\nSalvato in {nome_file}")