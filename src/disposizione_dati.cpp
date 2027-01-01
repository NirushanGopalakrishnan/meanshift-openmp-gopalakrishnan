#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <omp.h>

using namespace std;

const int N = 10000;
const int RIPETIZIONI = 5;

template <typename T>
struct Punto {
    T x, y, z;
};

template <typename T>
struct Punti {
    vector<T> x, y, z;
};

template <typename T>
double somma_pesi_aos(const vector<Punto<T>>& punti) {
    double totale = 0.0;
    #pragma omp parallel for reduction(+ : totale)
    for (int i = 0; i < N; i++) {
        const Punto<T>* p = punti.data();
        T x = p[i].x, y = p[i].y, z = p[i].z;
        T somma = 0;
        #pragma omp simd reduction(+ : somma)
        for (int j = 0; j < N; j++) {
            T dx = x - p[j].x;
            T dy = y - p[j].y;
            T dz = z - p[j].z;
            somma += exp(-(dx * dx + dy * dy + dz * dz) / 2);
        }
        totale += somma;
    }
    return totale;
}

template <typename T>
double somma_pesi_soa(const Punti<T>& punti) {
    double totale = 0.0;
    #pragma omp parallel for reduction(+ : totale)
    for (int i = 0; i < N; i++) {
        const T* px = punti.x.data();
        const T* py = punti.y.data();
        const T* pz = punti.z.data();
        T x = px[i], y = py[i], z = pz[i];
        T somma = 0;
        #pragma omp simd reduction(+ : somma)
        for (int j = 0; j < N; j++) {
            T dx = x - px[j];
            T dy = y - py[j];
            T dz = z - pz[j];
            somma += exp(-(dx * dx + dy * dy + dz * dz) / 2);
        }
        totale += somma;
    }
    return totale;
}

template <typename T>
void confronta(const char* tipo, int thread) {
    omp_set_num_threads(thread);

    mt19937 generatore(42);
    normal_distribution<double> normale(0.0, 1.0);
    vector<Punto<T>> aos(N);
    Punti<T> soa;
    for (int i = 0; i < N; i++) {
        aos[i].x = normale(generatore);
        aos[i].y = normale(generatore);
        aos[i].z = normale(generatore);
        soa.x.push_back(aos[i].x);
        soa.y.push_back(aos[i].y);
        soa.z.push_back(aos[i].z);
    }

    double totale_aos = somma_pesi_aos(aos);
    double totale_soa = somma_pesi_soa(soa);

    vector<double> tempi_aos, tempi_soa;
    for (int i = 0; i < RIPETIZIONI; i++) {
        double inizio = omp_get_wtime();
        totale_aos = somma_pesi_aos(aos);
        tempi_aos.push_back((omp_get_wtime() - inizio) * 1000);

        inizio = omp_get_wtime();
        totale_soa = somma_pesi_soa(soa);
        tempi_soa.push_back((omp_get_wtime() - inizio) * 1000);
    }
    sort(tempi_aos.begin(), tempi_aos.end());
    sort(tempi_soa.begin(), tempi_soa.end());
    double mediana_aos = tempi_aos[RIPETIZIONI / 2];
    double mediana_soa = tempi_soa[RIPETIZIONI / 2];

    const char* esito = "ok";
    if (abs(totale_aos - totale_soa) > 1e-4 * totale_soa) esito = "ERRATO";

    printf("%-8s %6d %10.2f %10.2f %10.2f  %s\n", tipo, thread, mediana_aos, mediana_soa,
           mediana_aos / mediana_soa, esito);
}

int main() {
    int max_thread = omp_get_max_threads();
    printf("%d punti in 3 dimensioni, tempi in millisecondi (mediana di %d)\n\n", N, RIPETIZIONI);
    printf("%-8s %6s %10s %10s %10s\n", "tipo", "thread", "AoS", "SoA", "guadagno");
    confronta<double>("double", 1);
    confronta<float>("float", 1);
    confronta<double>("double", max_thread);
    confronta<float>("float", max_thread);
    return 0;
}