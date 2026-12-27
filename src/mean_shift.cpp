#include "mean_shift.h"
#include <cmath>

using namespace std;

// fa salire un solo punto fino alla sua cima e restituisce quante iterazioni ha fatto
// x: posizione del punto (viene modificata), p: punti originali (solo letti)
static int sali(double* x, const double* p, int n, int d, double h, double eps, int max_iter,
                vector<double>& nuovo) {
    const double coeff = 1.0 / (2.0 * h * h);
    int it = 0;

    while (it < max_iter) {
        for (int k = 0; k < d; k++) nuovo[k] = 0.0;
        double somma_pesi = 0.0;

        // media pesata di tutti i punti originali
        for (int j = 0; j < n; j++) {
            double dist2 = 0.0;
            for (int k = 0; k < d; k++) {
                double diff = x[k] - p[j * d + k];
                dist2 += diff * diff;
            }
            double peso = exp(-dist2 * coeff);
            for (int k = 0; k < d; k++) nuovo[k] += peso * p[j * d + k];
            somma_pesi += peso;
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

Risultato mean_shift(const Dati& punti, double h, double eps, int max_iter) {
    const int n = punti.n;
    const int d = punti.d;
    const double* p = punti.valori.data();

    Risultato ris;
    ris.picchi = punti.valori;
    ris.iterazioni.assign(n, 0);

    vector<double> nuovo(d);
    for (int i = 0; i < n; i++) {
        ris.iterazioni[i] = sali(&ris.picchi[i * d], p, n, d, h, eps, max_iter, nuovo);
    }
    return ris;
}

Risultato mean_shift_parallelo(const Dati& punti, double h, double eps, int max_iter) {
    const int n = punti.n;
    const int d = punti.d;
    const double* p = punti.valori.data();

    Risultato ris;
    ris.picchi = punti.valori;
    ris.iterazioni.assign(n, 0);

    #pragma omp parallel
    {
        vector<double> nuovo(d);  // dichiarato qui dentro: ogni thread ha il suo

        #pragma omp for schedule(dynamic, 16)
        for (int i = 0; i < n; i++) {
            ris.iterazioni[i] = sali(&ris.picchi[i * d], p, n, d, h, eps, max_iter, nuovo);
        }
    }
    return ris;
}

vector<int> raggruppa(const vector<double>& picchi, int n, int d, double soglia,
                           vector<double>& centri) {
    vector<int> etichette(n);
    centri.clear();
    int num_centri = 0;

    for (int i = 0; i < n; i++) {
        const double* x = &picchi[i * d];
        int trovato = -1;

        for (int c = 0; c < num_centri && trovato < 0; c++) {
            double dist2 = 0.0;
            for (int k = 0; k < d; k++) {
                double diff = x[k] - centri[c * d + k];
                dist2 += diff * diff;
            }
            if (dist2 < soglia * soglia) trovato = c;
        }

        if (trovato < 0) {
            for (int k = 0; k < d; k++) centri.push_back(x[k]);
            trovato = num_centri++;
        }
        etichette[i] = trovato;
    }
    return etichette;
}