#include <stdio.h>
#include <omp.h>

int main(void)
{
    int datos[100], suma = 0;

    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    #pragma omp parallel for num_threads(4) default(none) shared(datos, suma)
    for (int i = 0; i < 100; i++) {
        #pragma omp atomic
        suma += datos[i];
    }

    printf("Suma = %d\n", suma);
    return 0;
}
