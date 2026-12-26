#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int n = atoi(argv[1]);
    int nhilos = atoi(argv[2]);

    int * vector = (int*)malloc(n*sizeof(int));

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

    int *iguales, *mayores, *sumaMayores;
    iguales = (int*)malloc(nhilos*sizeof(int));
    mayores = (int*)malloc(nhilos*sizeof(int));
    sumaMayores = (int*)malloc(nhilos*sizeof(int));

    int objetivo;
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, vector, nPar, nImp, objetivo, iguales, mayores, sumaMayores)
    {
        int id = omp_get_thread_num();

        #pragma omp for schedule(static, nhilos) reduction(+:nImp, nPar)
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
            printf("Cantidad de pares: %d\n", nPar);
            printf("Cantidad de imprares: %d\n", nImp);
            printf("Cantidad de 0s %d\n", n-nPar-nImp);
            
            if(nImp >= nPar){
                objetivo = 19;
            }else{
                objetivo = 25;
            }
        }

        int elementos = n / nhilos;
        int resto = n % nhilos;
        int elem = elementos;
        int inicio = id*elementos;
        
        if(id == 0){
            elem += resto;
        }else{
            inicio+= resto;
        }

        int local = 0, valores = 0, sumas = 0;
        for(int i = inicio ; i < inicio + elem ; i++){
            int numero = vector[i];
            if(numero > objetivo) valores++;
            if(numero < 0) numero = -numero;

            int suma = 0;
            while(numero >0){
                suma += numero % 10;
                numero = numero / 10;
            }

            if(suma == objetivo) local++;
            if(suma > objetivo) sumas++;
        }

        iguales[id] = local;
        mayores[id] = valores;
        sumaMayores[id] = sumas;
    }

    int cantidad = 0;
    for(int i = 0 ; i < nhilos ; i++){
        cantidad += iguales[i];
        printf("Hilo %d | Valores > %d : %d | Suma de cifras > %d: %d | Suma de cifras == %d: %d\n",
        i, objetivo, mayores[i], objetivo, sumaMayores[i], objetivo, iguales[i]);
    }

    printf("Cantidad de numeros cuyas cifras suman %d: %d\n", objetivo, cantidad);

    free(iguales);
    free(mayores);
    free(sumaMayores);
    free(vector);
    return 0;
}