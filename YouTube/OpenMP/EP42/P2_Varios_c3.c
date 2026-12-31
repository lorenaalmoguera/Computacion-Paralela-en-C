#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);

    int n500 = 500;
    int n200 = 200;
    double *v1 = (double*)malloc(n500*sizeof(double));
    double *v2 = (double*)malloc(n500*sizeof(double));
    double *v3 = (double*)malloc(n200*sizeof(double));
    double *v3auto = (double*)malloc(n200*sizeof(double));
    double *v3man = (double*)malloc(n200*sizeof(double));

    if(nhilos < 1 || nhilos > 12){
        printf("Número de hilos incorrecto\n");
        free(v1);
        free(v2);
        free(v3);
        free(v3auto);
        free(v3man);
        return -1;
    }  

    int elementos500 = n500 / nhilos;
    int resto500 = n500 % nhilos;

    int elementos200 = n200 / nhilos;
    int resto200 = n200 % nhilos;

    
    double prodauto = 0;
    double prodman;
    double prodglobalman = 0;

    #pragma omp parallel num_threads(nhilos) shared(v1, v2, v3, n500, n200, v3auto, elementos500, elementos200, prodauto)
    {
        #pragma omp master
        {
            FILE *f = fopen("vectores.bin", "rb");
            fread(v1, sizeof(double), n500, f);
            fread(v2, sizeof(double), n500, f);
            fread(v3, sizeof(double), n200, f);
            fclose(f);
        }

        #pragma omp barrier

        #pragma omp for schedule(static, elementos500) reduction(+: prodauto)
        for(int i = 0 ; i < n500 ; i++){
            prodauto += v1[i] * v2[i];
        }

        #pragma omp for schedule(static, elementos200) nowait
        for(int i = 0; i < n200 ; i++){
            v3auto[i] = v3[i] * prodauto;
        }

    }

    int* displ = (int*)malloc(nhilos*sizeof(int));
    int* sendcount = (int*)malloc(nhilos*sizeof(int));
    int* displ2 = (int*)malloc(nhilos*sizeof(int));
    int* sendcount2 = (int*)malloc(nhilos*sizeof(int));

    displ[0] = 0;
    displ2[0] = 0;
    sendcount[0] = elementos500 + resto500;
    sendcount2[0] = elementos200 + resto200;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos500;
        displ[i] = sendcount[i-1] + displ[i-1];

        sendcount2[i] = elementos200;
        displ2[i] = sendcount2[i-1] + displ2[i-1];
    }

    double* sumamanual = (double*)malloc(nhilos*sizeof(double));
    #pragma omp parallel num_threads(nhilos) shared(v1, v2, v3, v3auto, v3man, n500, n200, displ, sendcount, displ2, sendcount2, sumamanual, prodglobalman) private(prodman)
    {

        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];

        prodman = 0;
        for(int i = inicio ; i < fin ; i++){
            prodman += v1[i] * v2[i];
        }
        sumamanual[id] = prodman;

        #pragma omp barrier

        #pragma omp single
        {
            for(int i = 0 ; i < nhilos ; i++) prodglobalman+=sumamanual[i];
        }

        inicio = displ2[id];
        fin = displ2[id] + sendcount2[id];

        for(int i = inicio ; i < fin ; i++){
            v3man[i] = prodglobalman * v3[i];
        }
        
        #pragma omp barrier

        #pragma omp master
        {
            int iguales = 1;

            for(int i = 0 ; i < n200 ; i++){
                if(v3auto[i] != v3man[i]){
                    iguales = 0;
                    break;
                }
            }

            if(iguales == 1){
                printf("Los resultados son iguales\n");
            }else{
                printf("Los resultados son diferentes\n");
            }
        }
    }

    

    free(v1);
    free(v2);
    free(v3);
    free(v3auto);
    free(v3man);
    free(displ);
    free(displ2);
    free(sendcount);
    free(sendcount2);
    free(sumamanual);
    return 0;    
}