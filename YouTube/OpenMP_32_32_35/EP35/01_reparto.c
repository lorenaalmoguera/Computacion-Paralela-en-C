#include <stdio.h>
#include <omp.h>

int main(void)
{
    int hilo[13];

    #pragma omp parallel for num_threads(4) default(none) shared(hilo) schedule(static, 3)
    for (int i = 0; i < 12; i++) {
        hilo[i] = omp_get_thread_num();
    }
    printf("Hilos =");
    for (int i = 0; i < 12; i++) {
        printf(" %d", hilo[i]);
    }
    printf("\n");
    return 0;
}
