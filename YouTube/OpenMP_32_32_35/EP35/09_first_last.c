#include <stdio.h>
#include <omp.h>

int main(void)
{
    int base = 10, ultimo;

    #pragma omp parallel for num_threads(4) default(none) firstprivate(base) lastprivate(ultimo) schedule(static, 2)
    for (int i = 0; i < 8; i++) {

        ultimo = base + i;
        printf("Hilo %d, i = %d, valor = %d\n", omp_get_thread_num(), i, ultimo);
    }

    printf("Ultimo = %d\n", ultimo);
    return 0;
}
