#include <stdio.h>
#include <omp.h>

int main(void)
{
    int valor;

    #pragma omp parallel num_threads(4) default(none) private(valor)
    {
        int id = omp_get_thread_num();

        #pragma omp single copyprivate(valor)
        {
            valor = 100;
            printf("Ejecuta single el hilo %d\n", id);
        }

        valor += id;
        printf("Hilo %d = %d\n", id, valor);
    }
    return 0;
}
