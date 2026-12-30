#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <numeric>
#include <sstream>
#include <string>
#include <omp.h>
#include "mean_shift.h"

using namespace std;

// legge un CSV con intestazione: il numero di colonne decide la dimensione dei punti
Dati leggi_csv(const string& nome_file) {
    ifstream file(nome_file);
    if (!file) {
        fprintf(stderr, "Impossibile aprire %s\n", nome_file.c_str());
        exit(1);
    }

    Dati dati;
    string riga;
    getline(file, riga);
    dati.d = count(riga.begin(), riga.end(), ',') + 1;

    int num_riga = 1;
    while (getline(file, riga)) {
        num_riga++;
        if (riga.empty()) continue;
        stringstream ss(riga);
        string campo;
        int colonne = 0;
        while (getline(ss, campo, ',')) {
            try {
                dati.valori.push_back(stod(campo));
            } catch (...) {
                fprintf(stderr, "Valore non numerico alla riga %d: \"%s\"\n", num_riga, campo.c_str());
                exit(1);
            }
            colonne++;
        }
        if (colonne != dati.d) {
            fprintf(stderr, "La riga %d ha %d colonne invece di %d\n", num_riga, colonne, dati.d);
            exit(1);
        }
        dati.n++;
    }

    if (dati.n == 0) {
        fprintf(stderr, "Il file %s non contiene punti\n", nome_file.c_str());
        exit(1);
    }
    return dati;
}

void scrivi_etichette(const string& nome_file, const Dati& dati, const vector<int>& etichette) {
    ofstream file(nome_file);
    for (int k = 0; k < dati.d; k++) file << "x" << k << ",";
    file << "etichetta\n";
    for (int i = 0; i < dati.n; i++) {
        for (int k = 0; k < dati.d; k++) file << dati.valori[i * dati.d + k] << ",";
        file << etichette[i] << "\n";
    }
}

void scrivi_picchi(const string& nome_file, const Dati& dati, const vector<double>& picchi) {
    ofstream file(nome_file);
    file.precision(10);
    for (int k = 0; k < dati.d; k++) file << (k ? ",x" : "x") << k;
    file << "\n";
    for (int i = 0; i < dati.n; i++) {
        for (int k = 0; k < dati.d; k++) file << (k ? "," : "") << picchi[i * dati.d + k];
        file << "\n";
    }
}

void scrivi_iterazioni(const string& nome_file, const vector<int>& iterazioni) {
    ofstream file(nome_file);
    file << "iterazioni\n";
    for (int it : iterazioni) file << it << "\n";
}

double differenza_massima(const vector<double>& a, const vector<double>& b) {
    double massima = 0.0;
    for (size_t i = 0; i < a.size(); i++) massima = max(massima, abs(a[i] - b[i]));
    return massima;
}

Risultato lancia(const string& versione, const Dati& punti, double h, double eps, int max_iter) {
    if (versione == "parallelo") return mean_shift_parallelo(punti, h, eps, max_iter);
    if (versione == "simd") return mean_shift_simd(punti, h, eps, max_iter);
    if (versione == "float") return mean_shift_float(punti, h, eps, max_iter);
    return mean_shift(punti, h, eps, max_iter);
}

int main(int argc, char* argv[]) {
    vector<string> versioni = {"sequenziale", "parallelo", "simd", "float"};

    // con --solo-parallelo, --solo-simd... in fondo si lancia una sola versione, utile per le misure ripetute
    string ultimo = argv[argc - 1];
    if (ultimo.rfind("--solo-", 0) == 0) {
        string scelta = ultimo.substr(7);
        if (find(versioni.begin(), versioni.end(), scelta) == versioni.end()) {
            fprintf(stderr, "Versione sconosciuta: %s\n", scelta.c_str());
            return 1;
        }
        versioni = {scelta};
        argc--;
    }

    if (argc < 3) {
        printf("Uso: %s <file_punti.csv> <bandwidth> [file_uscita.csv] [--solo-<versione>]\n", argv[0]);
        printf("Versioni: sequenziale, parallelo, simd, float\n");
        return 1;
    }
    string file_punti = argv[1];
    char* fine;
    double h = strtod(argv[2], &fine);
    if (*fine != '\0' || !(h > 0)) {
        fprintf(stderr, "La bandwidth deve essere un numero maggiore di zero\n");
        return 1;
    }
    string file_uscita = argc > 3 ? argv[3] : "risultati/etichette.csv";

    const double eps = 1e-5 * h;
    const int max_iter = 300;

    Dati punti = leggi_csv(file_punti);
    printf("Letti %d punti di dimensione %d, %d thread\n", punti.n, punti.d, omp_get_max_threads());

    // lo scheduling si sceglie dal terminale con OMP_SCHEDULE, altrimenti si usa dynamic,16
    if (!getenv("OMP_SCHEDULE")) omp_set_schedule(omp_sched_dynamic, 16);

    // la prima versione fa da riferimento per le altre
    Risultato ris;
    vector<double> centri;
    vector<int> etichette;
    double tempo_rif = 0.0;

    for (size_t v = 0; v < versioni.size(); v++) {
        double inizio = omp_get_wtime();
        Risultato r = lancia(versioni[v], punti, h, eps, max_iter);
        double tempo = omp_get_wtime() - inizio;
        printf("Tempo %s: %.3f s", versioni[v].c_str(), tempo);

        vector<double> centri_r;
        vector<int> etichette_r = raggruppa(r.picchi, punti.n, punti.d, h / 2, centri_r);
        if (v == 0) {
            ris = r;
            centri = centri_r;
            etichette = etichette_r;
            tempo_rif = tempo;
        } else {
            int diverse = 0;
            for (int i = 0; i < punti.n; i++) diverse += etichette_r[i] != etichette[i];
            printf(" | speedup %.2f | differenza massima dei picchi %.1e | etichette diverse %d", tempo_rif / tempo,
                   differenza_massima(r.picchi, ris.picchi), diverse);
        }
        printf("\n");
    }

    int num_cluster = centri.size() / punti.d;

    auto [min_it, max_it] = minmax_element(ris.iterazioni.begin(), ris.iterazioni.end());
    double media_it = accumulate(ris.iterazioni.begin(), ris.iterazioni.end(), 0.0) / punti.n;

    int al_limite = count(ris.iterazioni.begin(), ris.iterazioni.end(), max_iter);
    printf("Iterazioni per punto: min %d, media %.1f, max %d\n", *min_it, media_it, *max_it);
    if (al_limite > 0) printf("Attenzione: %d punti hanno raggiunto il limite di %d iterazioni\n", al_limite, max_iter);
    printf("Cluster trovati: %d\n", num_cluster);
    for (int c = 0; c < num_cluster; c++) {
        printf("  centro %d: (", c);
        for (int k = 0; k < punti.d; k++) printf(k ? ", %.3f" : "%.3f", centri[c * punti.d + k]);
        printf(")\n");
    }

    scrivi_etichette(file_uscita, punti, etichette);
    scrivi_picchi("risultati/picchi.csv", punti, ris.picchi);
    scrivi_iterazioni("risultati/iterazioni.csv", ris.iterazioni);
    printf("Etichette salvate in %s, picchi in risultati/picchi.csv\n", file_uscita.c_str());
    return 0;
}