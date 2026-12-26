#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){  

    double* v = NULL;
    int n = atoi(argv[1]);
    int nhilos = atoi(argv[2]);
    int contador05 = 0;
    int contador_local;
    double maximo = 0;

    v = (double*)malloc(n*sizeof(double));
    double * maximos = (double*)malloc(nhilos*sizeof(double));
    int * contadores = (int*)malloc(nhilos*sizeof(int));

    srand(time(NULL));

    for(int i = 0 ; i < n ; i++){
        v[i] = rand() % 10001;
    }

    int elementos = n / (nhilos+1);

    #pragma omp parallel num_threads(nhilos) default(none) shared(v, n, nhilos, contador05, maximo, maximos, contadores, elementos) private(contador_local)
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
        for(int i = 0 ; i < n ; i++){
            v[i] = v[i] / maximo;
        }
        

        contador_local = 0;

        #pragma omp for schedule(static, elementos) reduction(+:contador05)
        for(int i = 0; i < n ; i++){
            if(v[i] > 0.5){
                contador05++;
                contador_local++;
            } 
        }


        contadores[id] = contador_local;
        
        printf("hilo %d ha calculado... Maximo global %.2f, maximo local %.2f, contador global %d, contador local %d\n", id, maximo, maximos[id], contador05, contadores[id]);
    }

    free(v);
    free(maximos);
    free(contadores);

    return 0;

}