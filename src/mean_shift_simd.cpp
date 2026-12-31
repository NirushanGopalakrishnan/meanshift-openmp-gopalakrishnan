#include "mean_shift.h"
#include <algorithm>
#include <cmath>

using namespace std;

#ifndef VETTORIZZA
#define VETTORIZZA true
#endif

const int DIM_BLOCCO = 512;
const int ESPONENTE_MAX = 80;

template <typename T>
int sposta_punto_simd(double* x, const vector<T>& valori, int n, int d, double h, double eps,
                      int max_iter, vector<double>& media) {
    T coeff = 1.0 / (2.0 * h * h);
    T distanze_quadrate[DIM_BLOCCO], pesi[DIM_BLOCCO];
    int iterazioni = 0;

    while (iterazioni < max_iter) {
        for (int k = 0; k < d; k++) media[k] = 0.0;
        double somma_pesi = 0.0;

        for (int inizio = 0; inizio < n; inizio += DIM_BLOCCO) {
            int punti_blocco = min(DIM_BLOCCO, n - inizio);

            for (int j = 0; j < punti_blocco; j++) distanze_quadrate[j] = 0;
            for (int k = 0; k < d; k++) {
                const T* valori_blocco = &valori[k * n + inizio];
                T coordinata = x[k];
                #pragma omp simd if(VETTORIZZA)
                for (int j = 0; j < punti_blocco; j++) {
                    T diff = coordinata - valori_blocco[j];
                    distanze_quadrate[j] += diff * diff;
                }
            }

            T somma_pesi_blocco = 0;
            #pragma omp simd if(VETTORIZZA) reduction(+ : somma_pesi_blocco)
            for (int j = 0; j < punti_blocco; j++) {
                T esponente = min(distanze_quadrate[j] * coeff, T(ESPONENTE_MAX));
                pesi[j] = exp(-esponente);
                somma_pesi_blocco += pesi[j];
            }
            somma_pesi += somma_pesi_blocco;

            for (int k = 0; k < d; k++) {
                const T* valori_blocco = &valori[k * n + inizio];
                T somma = 0;
                #pragma omp simd if(VETTORIZZA) reduction(+ : somma)
                for (int j = 0; j < punti_blocco; j++) somma += pesi[j] * valori_blocco[j];
                media[k] += somma;
            }
        }

        double spostamento_quadrato = 0.0;
        for (int k = 0; k < d; k++) {
            media[k] /= somma_pesi;
            double diff = media[k] - x[k];
            spostamento_quadrato += diff * diff;
            x[k] = media[k];
        }
        iterazioni++;

        if (spostamento_quadrato < eps * eps) break;
    }
    return iterazioni;
}

template <typename T>
Risultato mean_shift_vettorizzato(const Dati& punti, double h, double eps, int max_iter) {
    int n = punti.n;
    int d = punti.d;

    vector<T> valori(n * d);
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < d; k++) valori[k * n + i] = punti.valori[i * d + k];
    }

    Risultato risultato;
    risultato.picchi = punti.valori;
    risultato.iterazioni.resize(n);

    #pragma omp parallel
    {
        vector<double> media(d);

        #pragma omp for schedule(runtime)
        for (int i = 0; i < n; i++) {
            double* x = &risultato.picchi[i * d];
            risultato.iterazioni[i] = sposta_punto_simd(x, valori, n, d, h, eps, max_iter, media);
        }
    }
    return risultato;
}

Risultato mean_shift_simd(const Dati& punti, double h, double eps, int max_iter) {
    return mean_shift_vettorizzato<double>(punti, h, eps, max_iter);
}

Risultato mean_shift_float(const Dati& punti, double h, double eps, int max_iter) {
    return mean_shift_vettorizzato<float>(punti, h, eps, max_iter);
}