import os
import subprocess

CARTELLA = "dati/casi_limite"
os.makedirs(CARTELLA, exist_ok=True)

superati = 0
totale = 0


def crea_file(nome, righe, intestazione="x,y"):
    percorso = f"{CARTELLA}/{nome}.csv"
    with open(percorso, "w") as f:
        f.write(intestazione + "\n")
        for riga in righe:
            f.write(riga + "\n")
    return percorso


def esegui(file_punti, h=1.0, thread=4, scheduling="dynamic,16"):
    ambiente = os.environ.copy()
    ambiente["OMP_NUM_THREADS"] = str(thread)
    ambiente["OMP_SCHEDULE"] = scheduling
    comando = ["./build/meanshift", file_punti, str(h), f"{CARTELLA}/etichette.csv"]
    return subprocess.run(comando, env=ambiente, capture_output=True, text=True)


def versioni_uguali(uscita):
    righe = [riga for riga in uscita.splitlines() if riga.startswith("Tempo")]
    if len(righe) != 4 or "picchi 0.0e+00" not in righe[1]:
        return False
    return all(riga.endswith("etichette diverse 0") for riga in righe[1:])


def controlla(descrizione, corretto):
    global superati, totale
    totale += 1
    if corretto:
        superati += 1
        print(f"ok      {descrizione}")
    else:
        print(f"ERRORE  {descrizione}")


def controlla_cluster(descrizione, file_punti, cluster):
    r = esegui(file_punti)
    corretto = r.returncode == 0 and f"Cluster trovati: {cluster}\n" in r.stdout and versioni_uguali(r.stdout)
    controlla(f"{descrizione}: {cluster} cluster", corretto)


def controlla_errore(descrizione, file_punti, h=1.0):
    r = esegui(file_punti, h)
    controlla(f"{descrizione}: {r.stderr.strip()}", r.returncode == 1 and r.stderr.startswith("Errore"))


with open("dati/punti_2000.csv") as f:
    punti = f.read().split()[1:]

print("Dati particolari")
controlla_cluster("un solo punto", crea_file("un_punto", ["1.5,2.5"]), 1)
controlla_cluster("100 punti uguali", crea_file("punti_uguali", ["3,3"] * 100), 1)
controlla_cluster("un punto lontanissimo dagli altri", crea_file("isolato", punti + ["1000,1000"]), 6)
punti_3d = ["0,0,0", "0.1,0,0", "0,0.1,0", "10,10,10", "10.1,10,10", "10,10.1,10"]
controlla_cluster("punti in 3 dimensioni", crea_file("tre_dimensioni", punti_3d, "x,y,z"), 2)
r = esegui("dati/punti_2000.csv", 0.2)
controlla("bandwidth molto piccola: si ferma al limite di iterazioni", r.returncode == 0 and "limite" in r.stdout)

print("\nDati sbagliati")
controlla_errore("file mancante", f"{CARTELLA}/non_esiste.csv")
controlla_errore("file senza punti", crea_file("vuoto", []))
controlla_errore("colonna in più", crea_file("colonna_in_piu", ["1,2", "3,4,5"]))
controlla_errore("valore non numerico", crea_file("non_numerico", ["1,2", "3,ciao"]))
for h in ["0", "-1", "abc"]:
    controlla_errore(f"bandwidth {h}", "dati/punti_2000.csv", h)

print("\nThread e scheduling: tutte le versioni devono dare gli stessi cluster del sequenziale")
for n in [1, 10, 601]:
    file_punti = crea_file(f"primi_{n}", punti[:n])
    for thread in [1, 3, 7, 32]:
        corretto = True
        for scheduling in ["static", "dynamic,1024", "guided"]:
            r = esegui(file_punti, 1.0, thread, scheduling)
            if r.returncode != 0 or not versioni_uguali(r.stdout):
                corretto = False
        controlla(f"punti: {n}, thread: {thread}", corretto)

print(f"\nSuperati {superati} su {totale}")