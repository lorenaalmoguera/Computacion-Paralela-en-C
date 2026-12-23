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

    int * displ = (int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));

    int elementos = n / (nhilos+1);
    int resto = n % (nhilos+1);

    displ[0] = 0;
    sendcount[0] = elementos*2+resto;
    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = displ[i-1] + sendcount[i-1];
    }


    #pragma omp parallel num_threads(nhilos) default(none) shared(v, n, nhilos, contador05, maximo, maximos, displ, sendcount, contadores) private(contador_local)
    {   
        int id = omp_get_thread_num();


        #pragma omp for schedule(static, 1) reduction(max:maximo) 
        for(int j = 0 ; j < nhilos ; j++){
            int inicio = displ[j];
            int fin = displ[j] + sendcount[j];
            for(int i = inicio ; i < fin ; i++){
                if(v[i] > maximo){
                    maximo = v[i];
                    maximos[id] = maximo;
                }
            }
        }

        
        #pragma omp for schedule(static, 1)
        for(int j = 0 ; j < nhilos ; j++){
            int inicio = displ[j];
            int fin = displ[j] + sendcount[j];
            for(int i = inicio ; i < fin ; i++){
                v[i] = v[i] / maximo;
            }
        }

        contador_local = 0;

        #pragma omp for schedule(static, 1) reduction(+:contador05)
        for(int j = 0 ; j < nhilos ; j++){
            int inicio = displ[j];
            int fin = displ[j] + sendcount[j];
            for(int i = inicio; i < fin ; i++){
                if(v[i] > 0.5){
                    contador05++;
                    contador_local++;
                } 
            }
        }


        contadores[id] = contador_local;
        
        printf("hilo %d ha calculado... Maximo global %.2f, maximo local %.2f, contador global %d, contador local %d\n", id, maximo, maximos[id], contador05, contadores[id]);
    }

    free(v);
    free(maximos);
    free(contadores);
    free(displ);
    free(sendcount);

    return 0;

}