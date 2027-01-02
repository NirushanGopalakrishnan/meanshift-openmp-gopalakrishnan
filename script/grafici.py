import csv
import os
import matplotlib.pyplot as plt

CARTELLA = "relazione/figure"
COMPUTER = {"fisso": "Ryzen 7 5800X", "mac": "MacBook Air M4"}
BLU = "#257de0"
ARANCIONE = "#f47230"
VERDE = "#00b894"
GRIGIO = "#b5b5b5"

os.makedirs(CARTELLA, exist_ok=True)
plt.rcParams.update({"axes.spines.top": False, "axes.spines.right": False, "axes.grid": True,
                     "grid.color": "#e6e6e6", "axes.axisbelow": True, "legend.frameon": False})


def leggi_misure(computer, nome):
    with open(f"risultati/{computer}/misure_{nome}.csv") as f:
        return list(csv.DictReader(f))


def leggi_tabella(computer, nome):
    with open(f"risultati/{computer}/{nome}.txt") as f:
        return [riga.split() for riga in f.readlines()[3:]]


def mediana(misure, versione, thread=None, scheduling=None):
    for riga in misure:
        if riga["versione"] != versione:
            continue
        if thread is not None and int(riga["thread"]) != thread:
            continue
        if scheduling is not None and riga["scheduling"] != scheduling:
            continue
        return float(riga["mediana"])


def curva_speedup(misure, versione):
    sequenziale = mediana(misure, "sequenziale")
    thread = [int(riga["thread"]) for riga in misure if riga["versione"] == versione]
    speedup = [sequenziale / mediana(misure, versione, t) for t in thread]
    return thread, speedup


def asse_thread(riquadro, thread):
    riquadro.set_xscale("log", base=2)
    riquadro.set_xticks(thread, [str(t) for t in thread])
    riquadro.minorticks_off()
    riquadro.set_xlabel("numero di thread")


def scrivi_valori(riquadro, barre, formato="{:.2f}"):
    for barra in barre:
        x = barra.get_x() + barra.get_width() / 2
        riquadro.annotate(formato.format(barra.get_height()), (x, barra.get_height()), xytext=(0, 2),
                          textcoords="offset points", ha="center", fontsize=8)


def salva(nome):
    plt.tight_layout()
    plt.savefig(f"{CARTELLA}/{nome}.png", dpi=200)
    plt.close()
    print(f"Salvato {CARTELLA}/{nome}.png")


def grafico_speedup():
    figura, riquadri = plt.subplots(1, 2, figsize=(10, 4.2), sharey=True)
    for riquadro, computer in zip(riquadri, COMPUTER):
        misure = leggi_misure(computer, "thread_10000")
        for versione, colore in [("parallelo", BLU), ("simd", ARANCIONE), ("float", VERDE)]:
            thread, speedup = curva_speedup(misure, versione)
            if len(thread) == 0:
                continue
            riquadro.plot(thread, speedup, "-o", color=colore, label=versione)
            migliore = speedup.index(max(speedup))
            spazio = -15 if versione == "parallelo" else 7
            riquadro.annotate(f"{speedup[migliore]:.1f}", (thread[migliore], speedup[migliore]), xytext=(0, spazio),
                              textcoords="offset points", ha="center", fontsize=9)
        thread, _ = curva_speedup(misure, "parallelo")
        riquadro.plot(thread, thread, "--", color=GRIGIO, label="ideale con i soli thread")
        riquadro.set_yscale("log", base=2)
        riquadro.set_yticks([1, 2, 4, 8, 16, 32, 64, 128], ["1", "2", "4", "8", "16", "32", "64", "128"])
        asse_thread(riquadro, thread)
        riquadro.set_title(COMPUTER[computer])
    riquadri[0].set_ylabel("speedup sul sequenziale")
    riquadri[1].legend(loc="upper left", ncols=2)
    salva("speedup")


def grafico_dimensioni():
    dimensioni = [5000, 10000, 20000]
    tutte = [leggi_misure("fisso", f"thread_{n}") for n in dimensioni]
    figura, (sinistra, destra) = plt.subplots(1, 2, figsize=(10, 4))

    for versione, colore in [("sequenziale", GRIGIO), ("parallelo", BLU), ("simd", ARANCIONE), ("float", VERDE)]:
        thread = 1 if versione == "sequenziale" else 16
        tempi = [mediana(misure, versione, thread) for misure in tutte]
        sinistra.plot(dimensioni, tempi, "-o", color=colore, label=versione)
    sinistra.set_xscale("log")
    sinistra.set_yscale("log")
    sinistra.set_xticks(dimensioni, ["5.000", "10.000", "20.000"])
    sinistra.minorticks_off()
    sinistra.set_xlabel("numero di punti")
    sinistra.set_ylabel("secondi")
    sinistra.set_title("Tempo, versioni parallele con 16 thread")
    sinistra.legend(loc="upper left", ncols=2)
    sinistra.set_ylim(0.03, 400)

    for misure, n, stile in zip(tutte, ["5.000", "10.000", "20.000"], ["-o", "--s", ":^"]):
        thread, speedup = curva_speedup(misure, "parallelo")
        destra.plot(thread, speedup, stile, label=f"{n} punti")
    destra.plot([1, 2, 4, 8], [1, 2, 4, 8], "--", color=GRIGIO, label="ideale")
    asse_thread(destra, thread)
    destra.set_ylabel("speedup")
    destra.set_title("Speedup della versione parallela")
    destra.legend(loc="lower right")
    salva("dimensioni")


def grafico_scheduling():
    tipi = ["static", "static,1", "static,16", "dynamic,1", "dynamic,16", "dynamic,256", "dynamic,1000", "guided"]
    figura, riquadri = plt.subplots(2, 1, figsize=(9, 6.2))
    for riquadro, computer in zip(riquadri, COMPUTER):
        for nome, spazio, colore, etichetta in [("scheduling_10000", -0.2, BLU, "punti in ordine casuale"),
                                                ("scheduling_10000_ordinati", 0.2, ARANCIONE, "punti ordinati per difficoltà")]:
            misure = leggi_misure(computer, nome)
            tempi = [mediana(misure, "parallelo", scheduling=tipo) for tipo in tipi]
            barre = riquadro.bar([i + spazio for i in range(len(tipi))], tempi, 0.37, color=colore, label=etichetta)
            scrivi_valori(riquadro, barre)
        riquadro.set_xticks(range(len(tipi)), tipi)
        riquadro.set_ylabel("secondi")
        riquadro.set_title(COMPUTER[computer])
        riquadro.grid(axis="x", visible=False)
        riquadro.margins(y=0.12)
    riquadri[0].legend(loc="upper left")
    salva("scheduling")


def grafico_vettorizzazione():
    figura, riquadri = plt.subplots(1, 2, figsize=(9, 3.8))
    for riquadro, computer in zip(riquadri, COMPUTER):
        misure = leggi_misure(computer, "vettorizzazione_10000")
        for suffisso, spazio, colore, etichetta in [("_spento", -0.2, GRIGIO, "senza vettorizzazione"),
                                                    ("", 0.2, BLU, "con vettorizzazione")]:
            tempi = [mediana(misure, tipo + suffisso, 1) for tipo in ["simd", "float"]]
            scrivi_valori(riquadro, riquadro.bar([spazio, 1 + spazio], tempi, 0.37, color=colore, label=etichetta))
        riquadro.axhline(mediana(misure, "sequenziale"), color=ARANCIONE, linestyle="--", label="sequenziale")
        riquadro.set_xticks([0, 1], ["double", "float"])
        riquadro.set_title(COMPUTER[computer])
        riquadro.grid(axis="x", visible=False)
        riquadro.margins(y=0.35)
        riquadro.legend(loc="upper right", fontsize=8, ncols=2)
    riquadri[0].set_ylabel("secondi, 1 thread")
    salva("vettorizzazione")


def grafico_sincronizzazione():
    nomi = ["sequenziale", "critical\na ogni coppia", "atomic\na ogni coppia", "critical\na ogni punto",
            "atomic\na ogni punto", "reduction"]
    figura, riquadro = plt.subplots(figsize=(9, 4))
    for computer, spazio, colore in [("fisso", -0.2, BLU), ("mac", 0.2, ARANCIONE)]:
        tabella = leggi_tabella(computer, "sincronizzazione")
        tempi = [float(riga[-5]) for riga in tabella]
        barre = riquadro.bar([i + spazio for i in range(len(nomi))], tempi, 0.37, color=colore, label=COMPUTER[computer])
        scrivi_valori(riquadro, barre, "{:.1f}")
    riquadro.set_yscale("log")
    riquadro.set_ylim(1, 4000)
    riquadro.set_xticks(range(len(nomi)), nomi)
    riquadro.set_ylabel("millisecondi (scala logaritmica)")
    riquadro.grid(axis="x", visible=False)
    riquadro.legend()
    salva("sincronizzazione")


def grafico_disposizione():
    figura, riquadro = plt.subplots(figsize=(7.5, 3.6))
    for computer, spazio, colore in [("fisso", -0.2, BLU), ("mac", 0.2, ARANCIONE)]:
        tabella = leggi_tabella(computer, "disposizione_dati")
        guadagni = [float(riga[4]) for riga in tabella]
        barre = riquadro.bar([i + spazio for i in range(4)], guadagni, 0.37, color=colore, label=COMPUTER[computer])
        scrivi_valori(riquadro, barre)
    riquadro.axhline(1, color="black", linewidth=0.8)
    riquadro.set_xticks(range(4), ["double\n1 thread", "float\n1 thread", "double\ntutti i thread", "float\ntutti i thread"])
    riquadro.set_ylabel("tempo AoS / tempo SoA")
    riquadro.grid(axis="x", visible=False)
    riquadro.margins(y=0.2)
    riquadro.legend(loc="upper left", ncols=2)
    salva("disposizione_dati")


grafico_speedup()
grafico_dimensioni()
grafico_scheduling()
grafico_vettorizzazione()
grafico_sincronizzazione()
grafico_disposizione()