#include <stdio.h>
#include <omp.h>

int fp = 20;
#pragma omp threadprivate(fp)

int main(void)
{
    fp = 14;

    #pragma omp parallel num_threads(4) default(none) copyin(fp)
    {
        int id = omp_get_thread_num();
        int antes = fp;

        fp += id + 1;

        printf("Hilo %d: %d -> %d\n", id, antes, fp);
    }

    printf("Fuera = %d\n", fp);
    return 0;
}
