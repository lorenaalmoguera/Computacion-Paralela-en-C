#include <stdio.h>
#include <omp.h>

int main(void)
{
    int datos[100], suma = 0;

    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    #pragma omp parallel num_threads(4) default(none) shared(datos, suma)
    {
        int local = 0;

        #pragma omp for
        for (int i = 0; i < 100; i++) {
            local += datos[i];
        }

        #pragma omp critical
        {
            suma += local;
        }
    }

    printf("Suma = %d\n", suma);
    return 0;
}
