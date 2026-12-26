#include <stdlib.h>
#include <stdio.h>
#include <omp.h>
#include <time.h>

int main(int argc, char* argv[]){

    int n = atoi(argv[1]);
    int nhilos = atoi(argv[2]);

    int* vector = (int*)malloc(n*sizeof(int));

    int nPar = 0, nImp = 0;

    srand(time(NULL));

    for(int i = 0 ; i < n ; i++) vector[i] = rand() % 20001 - 10000;
    for(int i = 0 ; i < 100 ; i++) vector[i] = 0;
    for(int i = 0 ; i < n ; i++){
        int posicion = rand() % n;
        int aux = vector[i];
        vector[i] = vector[posicion];
        vector[posicion] = aux;
    }

    #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, vector) reduction(+:nImp, nPar)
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
    printf("Cantidad de imprares: %d\n", nImp);
    printf("Cantidad de 0s %d\n", n-nPar-nImp);

    int objetivo;
    if(nImp >= nPar){
        objetivo = 19;
    }else{
        objetivo = 25;
    }

    int cantidad_global = 0;
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, vector, objetivo, cantidad_global)
    {
        int id = omp_get_thread_num();
        int elementos = n / nhilos;
        int resto = n % nhilos;
        int elem = elementos;
        int inicio = id * elementos;

        if(id == 0){
            elem += resto;
        }else{
            inicio += resto;
        }

        int cantidad_local = 0;
        for(int i = inicio ; i < inicio + elem ; i++){
            int numero = vector[i];
            if(numero < 0) numero = -numero;

            int suma = 0;
            while(numero > 0){
                suma += numero % 10;
                numero = numero / 10;
            }

            if(suma == objetivo) cantidad_local++;
        }

        #pragma omp atomic
        cantidad_global += cantidad_local;
    }

    printf("Cantidad de numeros cuyas cifras suman %d : %d\n", objetivo, cantidad_global);
    free(vector);
    return 0;
}