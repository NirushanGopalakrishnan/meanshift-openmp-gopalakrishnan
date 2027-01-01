import argparse
import csv
import os
import statistics
import subprocess

parser = argparse.ArgumentParser(description="Ripete le misure dei tempi e calcola media, mediana, deviazione standard, minimo e massimo")
parser.add_argument("prova", choices=["thread", "scheduling", "vettorizzazione"], help="cosa far variare")
parser.add_argument("--n", type=int, default=10000, help="numero di punti dei dati")
parser.add_argument("--h", type=float, default=1.0, help="bandwidth")
parser.add_argument("--ripetizioni", type=int, default=5, help="almeno 2, altrimenti non c'è deviazione standard")
parser.add_argument("--thread", default="1,2,4,6,8,10", help="numeri di thread da provare")
parser.add_argument("--macchina", default="mac", help="nome del computer, cioè la cartella dentro risultati")
parser.add_argument("--ordinati", action="store_true", help="usa i punti ordinati da ordina_punti.py")
args = parser.parse_args()

file_punti = f"dati/punti_{args.n}.csv"
file_uscita = f"risultati/{args.macchina}/misure_{args.prova}_{args.n}.csv"
if args.ordinati:
    file_punti = f"dati/punti_{args.n}_ordinati.csv"
    file_uscita = f"risultati/{args.macchina}/misure_{args.prova}_{args.n}_ordinati.csv"
os.makedirs(f"risultati/{args.macchina}", exist_ok=True)

numeri_thread = [int(numero) for numero in args.thread.split(",")]
max_thread = max(numeri_thread)


def misura(versione, thread, scheduling):
    programma = "./build/meanshift"
    if versione.endswith("_spento"):
        programma = "./build/meanshift_senza_simd"
        versione = versione.replace("_spento", "")

    ambiente = os.environ.copy()
    ambiente["OMP_NUM_THREADS"] = str(thread)
    ambiente["OMP_SCHEDULE"] = scheduling
    comando = [programma, file_punti, str(args.h), f"--solo-{versione}"]
    uscita = subprocess.run(comando, env=ambiente, capture_output=True, text=True, check=True).stdout

    for riga in uscita.splitlines():
        if riga.startswith("Tempo"):
            return float(riga.split()[2])


prove = [("sequenziale", 1, "static")]
if args.prova == "thread":
    for versione in ["parallelo", "simd", "float"]:
        for thread in numeri_thread:
            prove.append((versione, thread, "dynamic,16"))
elif args.prova == "scheduling":
    for scheduling in ["static", "static,1", "static,16", "dynamic,1", "dynamic,16", "dynamic,256", "dynamic,1000", "guided"]:
        prove.append(("parallelo", max_thread, scheduling))
else:
    for thread in [1, max_thread]:
        for versione in ["simd_spento", "simd", "float_spento", "float"]:
            prove.append((versione, thread, "dynamic,16"))

print("Riscaldamento...")
misura("parallelo", max_thread, "dynamic,16")

tempi = {prova: [] for prova in prove}
for i in range(args.ripetizioni):
    print(f"Giro {i + 1} di {args.ripetizioni}")
    for prova in prove:
        tempi[prova].append(misura(*prova))

media_seq = statistics.mean(tempi[prove[0]])

with open(file_uscita, "w", newline="") as f:
    tabella = csv.writer(f)
    tabella.writerow(["punti", "versione", "thread", "scheduling", "media", "mediana", "dev_std", "min", "max", "speedup"])
    print()
    print("    versione thread   scheduling    media  mediana  dev.std      min      max  speedup")

    for prova in prove:
        versione, thread, scheduling = prova
        if versione == "sequenziale":
            scheduling = "-"
        media = statistics.mean(tempi[prova])
        mediana = statistics.median(tempi[prova])
        dev_std = statistics.stdev(tempi[prova])
        minimo = min(tempi[prova])
        massimo = max(tempi[prova])
        speedup = media_seq / media

        print(f"{versione:>12} {thread:>6} {scheduling:>12} {media:8.3f} {mediana:8.3f} {dev_std:8.3f} {minimo:8.3f} {massimo:8.3f} {speedup:8.2f}")
        tabella.writerow([args.n, versione, thread, scheduling, f"{media:.4f}", f"{mediana:.4f}", f"{dev_std:.4f}", minimo, massimo, f"{speedup:.3f}"])

print(f"\nSalvato in {file_uscita}")