#pragma once
#include <vector>

// n punti di dimensione d, salvati uno dopo l'altro: il punto i occupa valori[i*d ... i*d + d-1]
struct Dati {
    int n = 0;
    int d = 0;
    std::vector<double> valori;
};

struct Risultato {
    std::vector<double> picchi;      // dove è arrivato ogni punto, stesso formato di Dati::valori
    std::vector<int> iterazioni;     // quante iterazioni ha fatto ogni punto
};

Risultato mean_shift(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_parallelo(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_simd(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_float(const Dati& punti, double h, double eps, int max_iter);

// unisce i picchi più vicini di "soglia": restituisce l'etichetta del cluster di ogni punto
std::vector<int> raggruppa(const std::vector<double>& picchi, int n, int d, double soglia,
                           std::vector<double>& centri);