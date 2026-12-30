#include "mean_shift.h"
#include <algorithm>
#include <cmath>

using namespace std;

// la stessa versione si compila anche con la vettorizzazione spenta, per confrontare i tempi
#ifndef VETTORIZZA
#define VETTORIZZA true
#endif

// come sali, ma con i punti in formato SoA (prima tutte le x, poi tutte le y...)
// e i calcoli fatti a blocchi, con un ciclo semplice per ogni passaggio.
// T è il tipo usato nei calcoli, float o double: con float entrano il doppio dei numeri in un registro.
// La posizione del punto e i totali restano comunque in double
template <typename T>
static int sali_simd(double* x, const T* q, int n, int d, double h, double eps, int max_iter,
                     vector<double>& nuovo) {
    const int BLOCCO = 512;
    const T coeff = 1.0 / (2.0 * h * h);
    T dist2[BLOCCO], peso[BLOCCO];
    int it = 0;

    while (it < max_iter) {
        for (int k = 0; k < d; k++) nuovo[k] = 0.0;
        double somma_pesi = 0.0;

        for (int inizio = 0; inizio < n; inizio += BLOCCO) {
            const int m = min(BLOCCO, n - inizio);

            for (int j = 0; j < m; j++) dist2[j] = 0;
            for (int k = 0; k < d; k++) {
                const T* coord = q + (size_t)k * n + inizio;
                const T xk = x[k];
                #pragma omp simd if(simd : VETTORIZZA)
                for (int j = 0; j < m; j++) {
                    T diff = xk - coord[j];
                    dist2[j] += diff * diff;
                }
            }

            T pesi_blocco = 0;
            #pragma omp simd if(simd : VETTORIZZA) reduction(+ : pesi_blocco)
            for (int j = 0; j < m; j++) {
                // e^-80 è già zero in pratica: senza limite i float diventano così piccoli da rallentare la CPU
                T esponente = min(dist2[j] * coeff, T(80));
                peso[j] = exp(-esponente);
                pesi_blocco += peso[j];
            }
            somma_pesi += pesi_blocco;

            for (int k = 0; k < d; k++) {
                const T* coord = q + (size_t)k * n + inizio;
                T somma = 0;
                #pragma omp simd if(simd : VETTORIZZA) reduction(+ : somma)
                for (int j = 0; j < m; j++) somma += peso[j] * coord[j];
                nuovo[k] += somma;
            }
        }

        double spostamento2 = 0.0;
        for (int k = 0; k < d; k++) {
            nuovo[k] /= somma_pesi;
            double diff = nuovo[k] - x[k];
            spostamento2 += diff * diff;
            x[k] = nuovo[k];
        }
        it++;

        if (spostamento2 < eps * eps) break;
    }
    return it;
}

template <typename T>
static Risultato esegui(const Dati& punti, double h, double eps, int max_iter) {
    const int n = punti.n;
    const int d = punti.d;

    // copia dei punti in formato SoA
    vector<T> soa((size_t)n * d);
    for (int i = 0; i < n; i++)
        for (int k = 0; k < d; k++) soa[(size_t)k * n + i] = punti.valori[i * d + k];

    Risultato ris;
    ris.picchi = punti.valori;
    ris.iterazioni.assign(n, 0);

    #pragma omp parallel
    {
        vector<double> nuovo(d);

        #pragma omp for schedule(runtime)
        for (int i = 0; i < n; i++) {
            ris.iterazioni[i] = sali_simd(&ris.picchi[i * d], soa.data(), n, d, h, eps, max_iter, nuovo);
        }
    }
    return ris;
}

Risultato mean_shift_simd(const Dati& punti, double h, double eps, int max_iter) {
    return esegui<double>(punti, h, eps, max_iter);
}

Risultato mean_shift_float(const Dati& punti, double h, double eps, int max_iter) {
    return esegui<float>(punti, h, eps, max_iter);
}