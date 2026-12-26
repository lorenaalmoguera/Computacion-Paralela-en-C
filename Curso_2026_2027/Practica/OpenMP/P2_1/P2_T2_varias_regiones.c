/*

              Programa secuencial
                       │
              #pragma omp parallel
          ┌────────┬───┴────┬────────┐
          Hilo 0   Hilo 1   Hilo 2   Hilo 3
          │        │        │        │
          Calcular máximos locales
          │        │        │        │
              omp critical
          │        │        │        │
    ═══════════ omp barrier ═══════════
          │        │        │        │
              Normalizar vector
          │        │        │        │
              Contar mayores de 0,5
          │        │        │        │
               omp atomic
          └────────┴───┬────┴────────┘
                       │
              Programa secuencial



              a


                            Programa secuencial
                       │
        ╔════════════════════════════╗
        ║  PRIMERA REGIÓN PARALELA  ║
        ║                            ║
        ║  H0     H1     H2     H3  ║
        ║  Calcular máximos locales ║
        ║  Guardar máximos locales  ║
        ╚════════════════════════════╝
                       │
             Calcular máximo global
                       │
        ╔════════════════════════════╗
        ║  SEGUNDA REGIÓN PARALELA  ║
        ║                            ║
        ║  H0     H1     H2     H3  ║
        ║    Normalizar el vector   ║
        ╚════════════════════════════╝
                       │
        ╔════════════════════════════╗
        ║  TERCERA REGIÓN PARALELA  ║
        ║                            ║
        ║  H0     H1     H2     H3  ║
        ║  Calcular contadores      ║
        ║  Guardar contadores       ║
        ╚════════════════════════════╝
                       │
            Calcular contador global
                       │
                       FIN


*/


#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int n = atoi(argv[1]);
    int nhilos = atoi(argv[2]);

    double *v = (double*)malloc(n*sizeof(double));
    double *maximos = (double*)malloc(nhilos * sizeof(double));
    int *contadores = (int*)malloc(nhilos*sizeof(int));

    double maximo_global = 0;
    double maximo_local;

    int contador_global = 0;
    int contador_local;

    int * displ = (int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));

    int elementos = n / (nhilos+1);
    int resto = n % (nhilos+1);

    displ[0] = 0;
    sendcount[0] = elementos*2;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = displ[i-1] + sendcount[i-1];
    }

    srand(time(NULL));
    for(int i = 0 ; i < n ; i++){
        v[i] = rand() % 10001;
    }

    #pragma omp parallel num_threads(nhilos) default(none) shared(v, maximos, displ, sendcount) private(maximo_local)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];

        maximo_local = 0;

        for(int i = inicio ; i < fin ; i++){
            if(v[i] > maximo_local){
                maximo_local = v[i];
            }
        }

        maximos[id] = maximo_local;
    }

    for(int i = 0 ; i < nhilos ; i++){
        if(maximos[i] > maximo_global){
            maximo_global = maximos[i];
        }
    }

    #pragma omp parallel num_threads(nhilos) default(none) shared(v, maximo_global, elementos, n)
    {

        #pragma omp for schedule(static, elementos)
        for(int i = 0 ; i < n ; i++){
            v[i] = v[i] / maximo_global;
        }
        
    }


    #pragma omp parallel num_threads(nhilos) default(none) shared(v, contadores, displ, sendcount) private(contador_local)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];

        contador_local = 0;

        for(int i = inicio ; i < fin ; i++){
            if(v[i] > 0.5) contador_local++;
        }

        contadores[id] = contador_local;
    }

    for(int i = 0 ; i < nhilos ; i++){
        contador_global += contadores[i];
    }


    for(int i = 0 ; i < nhilos ; i++){
        printf("Soy el hilo %d. Mi maximo es %.2f y he contado %d elementos\n", i, maximos[i], contadores[i]);
    }

    printf("El maximo global es %.2f y el contador global es %d\n", maximo_global, contador_global);
    return 0;
}