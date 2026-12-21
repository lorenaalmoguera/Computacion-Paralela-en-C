#include <stdio.h>
#include <omp.h>

int main(void)
{
    const int n = 100;
    int suma = 0;
    int datos[n], parcial[4];

    for (int i = 0; i < n; i++) {
        datos[i] = i;
    }

    #pragma omp parallel num_threads(4) default(none) shared(datos, parcial, suma, n)
    {
        int id = omp_get_thread_num();
        int hilos = omp_get_num_threads();

        int elem_hilo = n / hilos;
        int resto = n % hilos;
        int elem = elem_hilo;

        if(id==0){
            elem+=resto;
        }

        int inicio = id * elem_hilo;
        if(id!=0){
            inicio+=resto;
        }

        int local = 0;
        for(int i = 0 ; i < elem ; i++){
            local += datos[inicio +i];
        }

        parcial[id] = local;

        #pragma omp barrier

        #pragma omp master
        {
            for (int j = 0; j < hilos; j++) {
                printf("Hilo %d = %d\n", j, parcial[j]);
                suma += parcial[j];
            }
        }
    }

    printf("Suma = %d\n", suma);
    return 0;
}
