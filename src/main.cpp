#include <algorithm>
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

    while (getline(file, riga)) {
        if (riga.empty()) continue;
        stringstream ss(riga);
        string campo;
        while (getline(ss, campo, ',')) dati.valori.push_back(stod(campo));
        dati.n++;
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

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("Uso: %s <file_punti.csv> <bandwidth> [file_uscita.csv]\n", argv[0]);
        return 1;
    }
    string file_punti = argv[1];
    double h = atof(argv[2]);
    string file_uscita = argc > 3 ? argv[3] : "risultati/etichette.csv";

    const double eps = 1e-5 * h;
    const int max_iter = 300;

    Dati punti = leggi_csv(file_punti);
    printf("Letti %d punti di dimensione %d\n", punti.n, punti.d);

    double inizio = omp_get_wtime();
    Risultato ris = mean_shift(punti, h, eps, max_iter);
    double tempo = omp_get_wtime() - inizio;

    vector<double> centri;
    vector<int> etichette = raggruppa(ris.picchi, punti.n, punti.d, h / 2, centri);
    int num_cluster = centri.size() / punti.d;

    auto [min_it, max_it] = minmax_element(ris.iterazioni.begin(), ris.iterazioni.end());
    double media_it = accumulate(ris.iterazioni.begin(), ris.iterazioni.end(), 0.0) / punti.n;

    printf("Tempo mean shift: %.3f s\n", tempo);
    printf("Iterazioni per punto: min %d, media %.1f, max %d\n", *min_it, media_it, *max_it);
    printf("Cluster trovati: %d\n", num_cluster);
    for (int c = 0; c < num_cluster; c++) {
        printf("  centro %d: (", c);
        for (int k = 0; k < punti.d; k++) printf(k ? ", %.3f" : "%.3f", centri[c * punti.d + k]);
        printf(")\n");
    }

    scrivi_etichette(file_uscita, punti, etichette);
    scrivi_picchi("risultati/picchi.csv", punti, ris.picchi);
    printf("Etichette salvate in %s, picchi in risultati/picchi.csv\n", file_uscita.c_str());
    return 0;
}