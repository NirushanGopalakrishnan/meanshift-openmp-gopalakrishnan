#include "mean_shift.h"
#include <cmath>

using namespace std;

Risultato mean_shift(const Dati& punti, double h, double eps, int max_iter) {
    const int n = punti.n;
    const int d = punti.d;
    const double* p = punti.valori.data();
    const double coeff = 1.0 / (2.0 * h * h);

    Risultato ris;
    ris.picchi = punti.valori;
    ris.iterazioni.assign(n, 0);

    vector<double> nuovo(d);

    for (int i = 0; i < n; i++) {
        double* x = &ris.picchi[i * d];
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
        ris.iterazioni[i] = it;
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