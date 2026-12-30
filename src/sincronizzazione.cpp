// Confronto tra critical, atomic e reduction.
// Si calcola la densità totale: la somma dei pesi gaussiani tra tutte le coppie di punti.
// La stessa somma si fa in due modi: aggiornando il totale una volta per coppia,
// oppure una volta per punto. I calcoli sono gli stessi, cambia solo quante volte ci si sincronizza.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <omp.h>

using namespace std;

const int N = 2000;
const int RIPETIZIONI = 5;
vector<double> px(N), py(N);

static inline double peso(int i, int j) {
    double dx = px[i] - px[j];
    double dy = py[i] - py[j];
    return exp(-(dx * dx + dy * dy) / 2.0);
}

static double densita(int i) {
    double somma = 0.0;
    for (int j = 0; j < N; j++) somma += peso(i, j);
    return somma;
}

double sequenziale() {
    double totale = 0.0;
    for (int i = 0; i < N; i++) totale += densita(i);
    return totale;
}

double coppia_critical() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            double p = peso(i, j);
            #pragma omp critical
            totale += p;
        }
    return totale;
}

double coppia_atomic() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            double p = peso(i, j);
            #pragma omp atomic
            totale += p;
        }
    return totale;
}

double punto_critical() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        double somma = densita(i);
        #pragma omp critical
        totale += somma;
    }
    return totale;
}

double punto_atomic() {
    double totale = 0.0;
    #pragma omp parallel for
    for (int i = 0; i < N; i++) {
        double somma = densita(i);
        #pragma omp atomic
        totale += somma;
    }
    return totale;
}

double con_reduction() {
    double totale = 0.0;
    #pragma omp parallel for reduction(+ : totale)
    for (int i = 0; i < N; i++) totale += densita(i);
    return totale;
}

double misura(const char* nome, const char* aggiornamenti, double (*funzione)(), double tempo_seq, double atteso) {
    vector<double> tempi;
    double risultato = 0.0;
    funzione();  // riscaldamento
    for (int r = 0; r < RIPETIZIONI; r++) {
        double inizio = omp_get_wtime();
        risultato = funzione();
        tempi.push_back(omp_get_wtime() - inizio);
    }
    sort(tempi.begin(), tempi.end());
    double mediana = tempi[RIPETIZIONI / 2];
    if (tempo_seq == 0.0) tempo_seq = mediana;
    if (atteso == 0.0) atteso = risultato;
    bool giusto = abs(risultato - atteso) < 1e-9 * atteso;
    printf("%-12s %-18s %10.2f %10.2f %10.2f %9.2f  %s\n", nome, aggiornamenti, mediana * 1000, tempi.front() * 1000,
           tempi.back() * 1000, tempo_seq / mediana, giusto ? "ok" : "ERRATO");
    return mediana;
}

int main() {
    mt19937 generatore(42);
    normal_distribution<double> normale(0.0, 3.0);
    for (int i = 0; i < N; i++) {
        px[i] = normale(generatore);
        py[i] = normale(generatore);
    }

    printf("%d punti, %d thread, tempi in millisecondi\n\n", N, omp_get_max_threads());
    printf("%-12s %-18s %10s %10s %10s %9s\n", "versione", "sincronizzazioni", "mediana", "min", "max", "speedup");

    double atteso = sequenziale();
    double seq = misura("sequenziale", "nessuna", sequenziale, 0.0, atteso);
    misura("critical", "una per coppia", coppia_critical, seq, atteso);
    misura("atomic", "una per coppia", coppia_atomic, seq, atteso);
    misura("critical", "una per punto", punto_critical, seq, atteso);
    misura("atomic", "una per punto", punto_atomic, seq, atteso);
    misura("reduction", "una per thread", con_reduction, seq, atteso);
    return 0;
}