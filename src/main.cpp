#include <cstdio>
#include <omp.h>

int main() {
    printf("Progetto compilato con CMake!\n");
    printf("Thread disponibili: %d\n", omp_get_max_threads());
    return 0;
}