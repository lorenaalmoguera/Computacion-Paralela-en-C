#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){


    if(argc != 3){
        printf("Uso: %s dimension nhilos\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    int nhilos = atoi(argv[2]);
    if(n < 100 || nhilos < 1){
        printf("Se necesitan al menos 100 elementos y un hilo.\n");
        return 1;
    }

    int* vector = (int*)malloc(n*sizeof(int));

    if(vector == NULL) return 1;

    int nPar = 0, nImp = 0;

    srand(time(NULL));
    
    for(int i = 0 ; i < n ; i++){
        vector[i] = rand() % 20001 - 10000;
    }

    for(int i = 0 ; i < 100 ; i++) vector[i] = 0;

    for(int i = 0 ; i < n ; i++){
        int posicion = rand()%n;
        int aux = vector[i];
        vector[i] = vector[posicion];
        vector[posicion] = aux;
    }

    #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, vector) reduction(+:nImp,nPar)
    {
        #pragma omp for schedule(static, nhilos)
        for(int i = 0 ; i < n ; i++){
            if(vector[i] != 0){
                if(vector[i] % 2 == 0){
                    nPar++;
                }else{
                    nImp++;
                }
            }
        }
    }

    printf("Cantidad de pares: %d\n", nPar);
    printf("Cantidad de impares: %d\n", nImp);
    printf("Cantidad de ceros: %d\n", n-nPar-nImp);

    int objetivo;
    if(nImp >= nPar){
        objetivo = 19;
    }else{
        objetivo = 25;
    }

    int cantidad = 0;
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, vector, objetivo, cantidad)
    {
        int id = omp_get_thread_num();
        int hilos = omp_get_num_threads();
        int elementos = n / hilos;
        int resto = n % hilos;
        int elem = elementos;
        int inicio = id * elementos;

        // El hilo 0 procesa tambien el resto.
        if(id == 0){
            elem += resto;
        }else{
            inicio += resto;
        }

        int local = 0;
        for(int i = inicio ; i < inicio + elem ; i++){
            int numero = vector[i];
            if(numero < 0) numero = -numero;

            int suma = 0;
            while(numero > 0){
                suma += numero % 10;
                numero = numero / 10;
            }

            if(suma == objetivo) local++;
        }

        #pragma omp atomic
        cantidad += local;
    }

    printf("Cantidad de numeros cuyas cifras suman %d: %d\n", objetivo, cantidad);

    free(vector);
    return 0;
}
