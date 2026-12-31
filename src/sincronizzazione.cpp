#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <omp.h>

using namespace std;

const int N = 2000;
const int RIPETIZIONI = 5;
vector<double> x(N), y(N);

double tempo_seq, totale_seq;

double peso(int i, int j) {
    double dx = x[i] - x[j];
    double dy = y[i] - y[j];
    return exp(-(dx * dx + dy * dy) / 2.0);
}

double somma_pesi(int i) {
    double somma = 0.0;
    for (int j = 0; j < N; j++) somma += peso(i, j);
    return somma;
}

double sequenziale() {
    double totale = 0.0;
    for (int i = 0; i < N; i++) totale += somma_pesi(i);
    return totale;
}

double critical_per_coppia() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            double peso_coppia = peso(i, j);
            #pragma omp critical
            totale += peso_coppia;
        }
    }
    return totale;
}

double atomic_per_coppia() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            double peso_coppia = peso(i, j);
            #pragma omp atomic
            totale += peso_coppia;
        }
    }
    return totale;
}

double critical_per_punto() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        double somma = somma_pesi(i);
        #pragma omp critical
        totale += somma;
    }
    return totale;
}

double atomic_per_punto() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        double somma = somma_pesi(i);
        #pragma omp atomic
        totale += somma;
    }
    return totale;
}

double con_reduction() {
    double totale = 0.0;
    #pragma omp parallel for reduction(+ : totale)
    for (int i = 0; i < N; i++) totale += somma_pesi(i);
    return totale;
}

void misura(const char* nome, const char* sincronizzazioni, double (*funzione)()) {
    vector<double> tempi;
    double totale = funzione();
    for (int i = 0; i < RIPETIZIONI; i++) {
        double inizio = omp_get_wtime();
        totale = funzione();
        tempi.push_back((omp_get_wtime() - inizio) * 1000);
    }
    sort(tempi.begin(), tempi.end());
    double mediana = tempi[RIPETIZIONI / 2];

    if (funzione == sequenziale) {
        tempo_seq = mediana;
        totale_seq = totale;
    }

    const char* esito = "ok";
    if (abs(totale - totale_seq) > 1e-9 * totale_seq) esito = "ERRATO";

    printf("%-12s %-18s %10.2f %10.2f %10.2f %9.3f  %s\n", nome, sincronizzazioni, mediana, tempi[0],
           tempi[RIPETIZIONI - 1], tempo_seq / mediana, esito);
}

int main() {
    mt19937 generatore(42);
    normal_distribution<double> normale(0.0, 3.0);
    for (int i = 0; i < N; i++) {
        x[i] = normale(generatore);
        y[i] = normale(generatore);
    }

    printf("%d punti, %d thread, tempi in millisecondi\n\n", N, omp_get_max_threads());
    printf("%-12s %-18s %10s %10s %10s %9s\n", "versione", "sincronizzazioni", "mediana", "min", "max", "speedup");

    misura("sequenziale", "nessuna", sequenziale);
    misura("critical", "una per coppia", critical_per_coppia);
    misura("atomic", "una per coppia", atomic_per_coppia);
    misura("critical", "una per punto", critical_per_punto);
    misura("atomic", "una per punto", atomic_per_punto);
    misura("reduction", "una per thread", con_reduction);
    return 0;
}