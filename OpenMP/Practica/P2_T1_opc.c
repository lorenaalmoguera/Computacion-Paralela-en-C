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

    int* iguales = (int*)malloc(nhilos * sizeof(int));
    int* mayores = (int*)malloc(nhilos * sizeof(int));
    int* sumasMayores = (int*)malloc(nhilos * sizeof(int));
    if(iguales == NULL || mayores == NULL || sumasMayores == NULL){
        free(vector);
        free(iguales);
        free(mayores);
        free(sumasMayores);
        return 1;
    }

    int objetivo, hilos;
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, vector, nPar, nImp, objetivo, hilos, iguales, mayores, sumasMayores)
    {
        int id = omp_get_thread_num();

        // La reduccion termina al finalizar el primer bucle.
        #pragma omp for schedule(static, nhilos) reduction(+:nImp,nPar)
        for(int i = 0 ; i < n ; i++){
            if(vector[i] != 0){
                if(vector[i] % 2 == 0){
                    nPar++;
                }else{
                    nImp++;
                }
            }
        }

        #pragma omp single
        {
            hilos = omp_get_num_threads();
            if(nImp >= nPar){
                objetivo = 19;
            }else{
                objetivo = 25;
            }
        }

        // Reparto manual. El hilo 0 procesa tambien el resto.
        int elementos = n / hilos;
        int resto = n % hilos;
        int elem = elementos;
        int inicio = id * elementos;
        if(id == 0){
            elem += resto;
        }else{
            inicio += resto;
        }

        int local = 0, valores = 0, sumas = 0;
        for(int i = inicio ; i < inicio + elem ; i++){
            int numero = vector[i];
            if(numero > objetivo) valores++;
            if(numero < 0) numero = -numero;

            int suma = 0;
            while(numero > 0){
                suma += numero % 10;
                numero = numero / 10;
            }

            if(suma == objetivo) local++;
            if(suma > objetivo) sumas++;
        }

        iguales[id] = local;
        mayores[id] = valores;
        sumasMayores[id] = sumas;
    }

    // El hilo secuencial recoge e imprime los resultados.
    printf("Cantidad de pares: %d\n", nPar);
    printf("Cantidad de impares: %d\n", nImp);
    printf("Cantidad de ceros: %d\n", n-nPar-nImp);

    int cantidad = 0;
    for(int i = 0 ; i < hilos ; i++){
        cantidad += iguales[i];
        printf("Hilo %d | Valores > %d: %d | Suma de cifras > %d: %d | Suma de cifras == %d: %d\n",
               i, objetivo, mayores[i], objetivo, sumasMayores[i], objetivo, iguales[i]);
    }
    printf("Cantidad de numeros cuyas cifras suman %d: %d\n", objetivo, cantidad);

    free(iguales);
    free(mayores);
    free(sumasMayores);
    free(vector);
    return 0;
}