#include "mean_shift.h"
#include <algorithm>
#include <cmath>

using namespace std;

// come sali, ma con i punti in formato SoA (prima tutte le x, poi tutte le y...)
// e i calcoli fatti a blocchi, con un ciclo semplice per ogni passaggio
static int sali_simd(double* x, const double* q, int n, int d, double h, double eps, int max_iter,
                     vector<double>& nuovo) {
    const int BLOCCO = 512;
    const double coeff = 1.0 / (2.0 * h * h);
    double dist2[BLOCCO], peso[BLOCCO];
    int it = 0;

    while (it < max_iter) {
        for (int k = 0; k < d; k++) nuovo[k] = 0.0;
        double somma_pesi = 0.0;

        for (int inizio = 0; inizio < n; inizio += BLOCCO) {
            const int m = min(BLOCCO, n - inizio);

            for (int j = 0; j < m; j++) dist2[j] = 0.0;
            for (int k = 0; k < d; k++) {
                const double* coord = q + (size_t)k * n + inizio;
                const double xk = x[k];
                #pragma omp simd
                for (int j = 0; j < m; j++) {
                    double diff = xk - coord[j];
                    dist2[j] += diff * diff;
                }
            }

            #pragma omp simd reduction(+ : somma_pesi)
            for (int j = 0; j < m; j++) {
                peso[j] = exp(-dist2[j] * coeff);
                somma_pesi += peso[j];
            }

            for (int k = 0; k < d; k++) {
                const double* coord = q + (size_t)k * n + inizio;
                double somma = 0.0;
                #pragma omp simd reduction(+ : somma)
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

Risultato mean_shift_simd(const Dati& punti, double h, double eps, int max_iter) {
    const int n = punti.n;
    const int d = punti.d;

    // copia dei punti in formato SoA
    vector<double> soa((size_t)n * d);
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