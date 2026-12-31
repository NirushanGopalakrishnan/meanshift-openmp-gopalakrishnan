#pragma once
#include <vector>

struct Dati {
    int n = 0;
    int d = 0;
    std::vector<double> valori;
};

struct Risultato {
    std::vector<double> picchi;
    std::vector<int> iterazioni;
};

Risultato mean_shift(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_parallelo(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_simd(const Dati& punti, double h, double eps, int max_iter);
Risultato mean_shift_float(const Dati& punti, double h, double eps, int max_iter);

std::vector<int> raggruppa(const std::vector<double>& picchi, int n, int d, double soglia,
                           std::vector<double>& centri);