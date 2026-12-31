#include "mean_shift.h"
#include <cmath>

using namespace std;

int sposta_punto(double* x, const Dati& punti, double h, double eps, int max_iter, vector<double>& media) {
    int n = punti.n;
    int d = punti.d;
    double coeff = 1.0 / (2.0 * h * h);
    int iterazioni = 0;

    while (iterazioni < max_iter) {
        for (int k = 0; k < d; k++) media[k] = 0.0;
        double somma_pesi = 0.0;

        for (int j = 0; j < n; j++) {
            double distanza_quadrata = 0.0;
            for (int k = 0; k < d; k++) {
                double diff = x[k] - punti.valori[j * d + k];
                distanza_quadrata += diff * diff;
            }
            double peso = exp(-distanza_quadrata * coeff);
            for (int k = 0; k < d; k++) media[k] += peso * punti.valori[j * d + k];
            somma_pesi += peso;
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

Risultato mean_shift(const Dati& punti, double h, double eps, int max_iter) {
    int n = punti.n;
    int d = punti.d;

    Risultato risultato;
    risultato.picchi = punti.valori;
    risultato.iterazioni.resize(n);

    vector<double> media(d);
    for (int i = 0; i < n; i++) {
        risultato.iterazioni[i] = sposta_punto(&risultato.picchi[i * d], punti, h, eps, max_iter, media);
    }
    return risultato;
}

Risultato mean_shift_parallelo(const Dati& punti, double h, double eps, int max_iter) {
    int n = punti.n;
    int d = punti.d;

    Risultato risultato;
    risultato.picchi = punti.valori;
    risultato.iterazioni.resize(n);

    #pragma omp parallel
    {
        vector<double> media(d);

        #pragma omp for schedule(runtime)
        for (int i = 0; i < n; i++) {
            risultato.iterazioni[i] = sposta_punto(&risultato.picchi[i * d], punti, h, eps, max_iter, media);
        }
    }
    return risultato;
}

vector<int> raggruppa(const vector<double>& picchi, int n, int d, double soglia, vector<double>& centri) {
    vector<int> etichette(n);
    int num_centri = 0;
    centri.clear();

    for (int i = 0; i < n; i++) {
        int cluster = -1;
        for (int j = 0; j < num_centri; j++) {
            double distanza_quadrata = 0.0;
            for (int k = 0; k < d; k++) {
                double diff = picchi[i * d + k] - centri[j * d + k];
                distanza_quadrata += diff * diff;
            }
            if (distanza_quadrata < soglia * soglia) {
                cluster = j;
                break;
            }
        }

        if (cluster == -1) {
            for (int k = 0; k < d; k++) centri.push_back(picchi[i * d + k]);
            cluster = num_centri;
            num_centri++;
        }
        etichette[i] = cluster;
    }
    return etichette;
}