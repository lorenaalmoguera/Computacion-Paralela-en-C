#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);
    
    int contador = 0;
    int contador_local;

    double maximo = 0;

    double * v = (double*)malloc(n*sizeof(double));
    double * maximos = (double*)malloc(nhilos*sizeof(double));
    int * contadores = (int*)malloc(nhilos*sizeof(int));


    int elementos = n / (nhilos + 1);

    srand(time(NULL));
    for(int i = 0 ; i < n ; i++) v[i] = rand() % 10001;
    
    #pragma omp parallel num_threads(nhilos) default(none) shared(v, n, nhilos, contador, maximo, maximos, contadores, elementos) private(contador_local)
    {
        int id = omp_get_thread_num();

        #pragma omp for schedule(static, elementos) reduction(max:maximo)
        for(int i = 0 ; i < n ; i++){
            if(v[i] > maximo){
                maximo = v[i];
                maximos[id] = maximo;
            }
        }

    
        #pragma omp for schedule(static, elementos)
        for(int i = 0 ; i < n ; i++) v[i] = v[i] / maximo;


        contador_local = 0;
        #pragma omp for schedule(static, elementos) reduction(+:contador)
        for(int i = 0 ; i < n ; i++){
            if(v[i] > 0.5){
                contador_local++;
                contador++;
            }
        }

        contadores[id] = contador_local;

        printf("Soy el hilo %d y he calculado %.2f. He contado %d\n", id, maximos[id], contador_local);
    }


    printf("Soy el hilo 0. Maximo global %.2f y contador global %d\n", maximo, contador);

    for(int i = 0 ; i < nhilos ; i++){
        printf("Hilo %d : Vector maximos %.2f\n", i, maximos[i]);
        printf("Hilo %d : Vector contadores %d\n", i, contadores[i]);
    }

    free(v);
    free(maximos);
    free(contadores);
}
