#include <stdio.h>
#include <omp.h>

int main(void)
{
    int a[10], b[10], automatico = 0, manual = 0;

    for (int i = 0; i < 10; i++) {
        a[i] = i;
        b[i] = 2 * i;
    }

    #pragma omp parallel for num_threads(4) default(none) shared(a, b) schedule(static, 2) reduction(+:automatico)
    for (int i = 0; i < 10; i++) {

        automatico += a[i] * b[i];
    }

    #pragma omp parallel num_threads(4) default(none) shared(a, b, manual)
    {
        int parcial = 0;

        #pragma omp for schedule(static, 2)
        for (int i = 0; i < 10; i++) {
            parcial += a[i] * b[i];
        }

        printf("Hilo %d = %d\n", omp_get_thread_num(), parcial);

        #pragma omp critical
        {
            manual += parcial;
        }
    }

    printf("Con reduction = %d, sin reduction = %d\n", automatico, manual);
    return 0;
}
