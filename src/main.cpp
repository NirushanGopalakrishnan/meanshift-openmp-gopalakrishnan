#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <omp.h>
#include "mean_shift.h"

using namespace std;

void errore(const string& messaggio) {
    fprintf(stderr, "Errore: %s\n", messaggio.c_str());
    exit(1);
}

double leggi_numero(const string& testo) {
    char* resto;
    double valore = strtod(testo.c_str(), &resto);
    if (testo.empty() || *resto != '\0') errore("\"" + testo + "\" non è un numero");
    return valore;
}

Dati leggi_csv(const string& nome_file) {
    ifstream file(nome_file);
    if (!file) errore("impossibile aprire " + nome_file);

    Dati punti;
    string riga, campo;
    getline(file, riga);
    punti.d = count(riga.begin(), riga.end(), ',') + 1;

    while (getline(file, riga)) {
        if (riga.empty()) continue;
        stringstream ss(riga);
        int colonne = 0;
        while (getline(ss, campo, ',')) {
            punti.valori.push_back(leggi_numero(campo));
            colonne++;
        }
        if (colonne != punti.d) errore("numero di colonne sbagliato nella riga \"" + riga + "\"");
        punti.n++;
    }

    if (punti.n == 0) errore("il file " + nome_file + " non contiene punti");
    return punti;
}

void scrivi_etichette(const string& nome_file, const Dati& punti, const vector<int>& etichette) {
    ofstream file(nome_file);
    for (int k = 0; k < punti.d; k++) file << "x" << k << ",";
    file << "etichetta\n";
    for (int i = 0; i < punti.n; i++) {
        for (int k = 0; k < punti.d; k++) file << punti.valori[i * punti.d + k] << ",";
        file << etichette[i] << "\n";
    }
}

void scrivi_picchi(const string& nome_file, const vector<double>& picchi, int n, int d) {
    ofstream file(nome_file);
    file.precision(10);
    file << "x0";
    for (int k = 1; k < d; k++) file << ",x" << k;
    file << "\n";
    for (int i = 0; i < n; i++) {
        file << picchi[i * d];
        for (int k = 1; k < d; k++) file << "," << picchi[i * d + k];
        file << "\n";
    }
}

void scrivi_iterazioni(const string& nome_file, const vector<int>& iterazioni) {
    ofstream file(nome_file);
    file << "iterazioni\n";
    for (size_t i = 0; i < iterazioni.size(); i++) file << iterazioni[i] << "\n";
}

Risultato esegui(const string& versione, const Dati& punti, double h, double eps, int max_iter) {
    if (versione == "sequenziale") return mean_shift(punti, h, eps, max_iter);
    if (versione == "parallelo") return mean_shift_parallelo(punti, h, eps, max_iter);
    if (versione == "simd") return mean_shift_simd(punti, h, eps, max_iter);
    if (versione == "float") return mean_shift_float(punti, h, eps, max_iter);
    errore("versione sconosciuta: " + versione);
    return {};
}

void stampa_confronto(const vector<double>& picchi, const vector<double>& primi_picchi,
                      const vector<int>& etichette, const vector<int>& prime_etichette) {
    double differenza_max = 0.0;
    for (size_t i = 0; i < picchi.size(); i++) differenza_max = max(differenza_max, abs(picchi[i] - primi_picchi[i]));

    int etichette_diverse = 0;
    for (size_t i = 0; i < etichette.size(); i++) {
        if (etichette[i] != prime_etichette[i]) etichette_diverse++;
    }
    printf(" | differenza massima dei picchi %.1e | etichette diverse %d", differenza_max, etichette_diverse);
}

void stampa_iterazioni(const vector<int>& iterazioni, int max_iter) {
    int minimo = max_iter, massimo = 0, arrivati_al_limite = 0;
    double somma = 0.0;
    for (size_t i = 0; i < iterazioni.size(); i++) {
        minimo = min(minimo, iterazioni[i]);
        massimo = max(massimo, iterazioni[i]);
        somma += iterazioni[i];
        if (iterazioni[i] == max_iter) arrivati_al_limite++;
    }
    printf("Iterazioni per punto: min %d, media %.1f, max %d\n", minimo, somma / iterazioni.size(), massimo);
    if (arrivati_al_limite > 0) {
        printf("Attenzione: %d punti hanno raggiunto il limite di %d iterazioni\n", arrivati_al_limite, max_iter);
    }
}

void stampa_centri(const vector<double>& centri, int d) {
    int num_cluster = centri.size() / d;
    printf("Cluster trovati: %d\n", num_cluster);
    for (int i = 0; i < num_cluster; i++) {
        printf("  centro %d: (%.3f", i, centri[i * d]);
        for (int k = 1; k < d; k++) printf(", %.3f", centri[i * d + k]);
        printf(")\n");
    }
}

int main(int argc, char* argv[]) {
    vector<string> versioni = {"sequenziale", "parallelo", "simd", "float"};

    string ultimo_argomento = argv[argc - 1];
    if (ultimo_argomento.substr(0, 7) == "--solo-") {
        versioni = {ultimo_argomento.substr(7)};
        argc--;
    }

    if (argc < 3) {
        printf("Uso: %s <file_punti.csv> <bandwidth> [file_uscita.csv] [--solo-<versione>]\n", argv[0]);
        printf("Versioni: sequenziale, parallelo, simd, float\n");
        return 1;
    }
    string file_punti = argv[1];
    double h = leggi_numero(argv[2]);
    if (h <= 0 || isnan(h)) errore("la bandwidth deve essere maggiore di zero");
    string file_uscita = "risultati/etichette.csv";
    if (argc > 3) file_uscita = argv[3];

    double eps = 1e-5 * h;
    int max_iter = 300;

    if (getenv("OMP_SCHEDULE") == nullptr) omp_set_schedule(omp_sched_dynamic, 16);

    Dati punti = leggi_csv(file_punti);
    printf("Letti %d punti di dimensione %d, %d thread\n", punti.n, punti.d, omp_get_max_threads());

    Risultato primo;
    vector<int> prime_etichette;
    vector<double> primi_centri;
    double primo_tempo = 0.0;

    for (size_t i = 0; i < versioni.size(); i++) {
        double inizio = omp_get_wtime();
        Risultato risultato = esegui(versioni[i], punti, h, eps, max_iter);
        double tempo = omp_get_wtime() - inizio;

        vector<double> centri;
        vector<int> etichette = raggruppa(risultato.picchi, punti.n, punti.d, h / 2, centri);

        printf("Tempo %s: %.3f s", versioni[i].c_str(), tempo);
        if (i == 0) {
            primo = risultato;
            prime_etichette = etichette;
            primi_centri = centri;
            primo_tempo = tempo;
        } else {
            printf(" | speedup %.2f", primo_tempo / tempo);
            stampa_confronto(risultato.picchi, primo.picchi, etichette, prime_etichette);
        }
        printf("\n");
    }

    stampa_iterazioni(primo.iterazioni, max_iter);
    stampa_centri(primi_centri, punti.d);

    scrivi_etichette(file_uscita, punti, prime_etichette);
    scrivi_picchi("risultati/picchi.csv", primo.picchi, punti.n, punti.d);
    scrivi_iterazioni("risultati/iterazioni.csv", primo.iterazioni);
    printf("Etichette salvate in %s, picchi in risultati/picchi.csv\n", file_uscita.c_str());
    return 0;
}