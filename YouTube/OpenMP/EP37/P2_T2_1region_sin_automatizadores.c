#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);

    double maximo = 0;
    double maximo_local;

    int contador = 0;
    int contador_local;

    double * v = (double*)malloc(n*sizeof(double));
    double * maximos = (double*)malloc(nhilos*sizeof(double));
    int * contadores = (int*)malloc(nhilos*sizeof(int));
    
    int * displ =(int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));

    srand(time(NULL));

    for(int i = 0 ; i < n ; i++) v[i] = rand () % 10001;

    int elementos = n / (nhilos+1);
    int resto = n % (nhilos+1);

    displ[0] = 0;
    sendcount[0] = elementos + elementos + resto;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = sendcount[i-1] + displ[i-1];
    }

    #pragma omp parallel num_threads(nhilos) default(none) shared(v, n, nhilos, contador, maximo, maximos, contadores, displ, sendcount) private(maximo_local, contador_local)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];

        maximo_local = 0;
        contador_local = 0;

        for(int i = inicio ; i < fin ; i++){
            if(v[i] > maximo_local){
                maximo_local = v[i];
            }
        }

        maximos[id] = maximo_local;

        #pragma omp critical
        {
            if(maximo_local > maximo){
                maximo = maximo_local;
            }
        }

        #pragma omp barrier

        for(int i = inicio ; i < fin ; i++){
            v[i] = v[i] / maximo;
        }

        for(int i = inicio ; i < fin ; i++){
            if(v[i] > 0.5) contador_local++;
        }
        
        contadores[id] = contador_local;

        #pragma omp atomic
        contador += contador_local;

        printf("Soy el hilo %d y he calculado %.2f. He contado %d\n", id, maximo_local, contador_local);
    }

    printf("Soy el hilo 0. Maximo global %.2f y contador global %d\n", maximo, contador);

    for(int i = 0 ; i < nhilos ; i++){
        printf("Hilo %d : Vector maximos %.2f\n", i, maximos[i]);
        printf("Hilo %d : Vector contadores %d\n", i, contadores[i]);
    }

    free(v);
    free(maximos);
    free(contadores);
    free(displ);
    free(sendcount);

    return 0;
}