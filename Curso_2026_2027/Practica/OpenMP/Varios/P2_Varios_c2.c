#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

int main(int arc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int N = 1000;
    double **matriz_or = (double**)malloc(N*sizeof(double*));
    for(int i = 0 ; i < N ; i++) matriz_or[i] = (double*)malloc(N*sizeof(double));

    double *pos = (double*)malloc((N/2)*sizeof(double));
    double neg;
    double sumapos = 0;
    double *vneg = (double*)malloc((N/2)*sizeof(double));

    int elementos = (N/2) / nhilos;
    int resto = (N/2) % nhilos;

    int* displ = (int*)malloc(nhilos*sizeof(int));
    int* sendcount = (int*)malloc(nhilos*sizeof(int));

    displ[0] = 0;
    sendcount[0] = elementos + resto;
    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = sendcount[i-1] + displ[i-1];
    }

    double maximo_local;
    #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, N, matriz_or, displ, sendcount, pos, vneg, elementos) private(neg, maximo_local)
    {

        #pragma omp master
        {
            FILE *f = fopen("matriz.bin", "rb");
            for(int i = 0 ; i < N ; i++){
                fread(matriz_or[i], sizeof(double), N, f);
            }

            fclose(f);
        }
        #pragma omp barrier

        /**
         * Calcular el mayor valor positivo de cada una de las primeras 500 columnnas y almacenarlo en memoria con automatizadores
         */
        #pragma omp for schedule(static, elementos)
        for(int j = 0 ; j < N/2 ; j++){
            maximo_local = 0;
            for(int i = 0 ; i < N ; i++){
                if(matriz_or[i][j] > maximo_local){
                    maximo_local = matriz_or[i][j];
                }
            }
            pos[j] = maximo_local;
        }

        
        #pragma omp single nowait
        {
            FILE *f1 = fopen("vectorpos.bin", "wb");
            for(int i = 0 ; i < N/2 ; i++) printf("%.2f\n", pos[i]);
            fwrite(pos, sizeof(double), N/2, f1);
            fclose(f1);
        }

    }

    /**
    * Calcular el mayor valor negativo y almacenarlo en memoria sin automatizadores
    */
    #pragma omp parallel num_threads(nhilos) default(none) shared(matriz_or, vneg, N, displ, sendcount) private(neg)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id] + N/2;
        int fin = inicio + sendcount[id];

        for(int j = inicio ; j < fin; j++){
            neg = 0;
            for(int i = 0 ; i < N ; i++){
                if(matriz_or[i][j] < 0){
                    if(neg == 0){
                        neg = matriz_or[i][j];
                    }else if(matriz_or[i][j] > neg){
                        neg = matriz_or[i][j];
                    }
                }

            }
            vneg[j-N/2] = neg;
        }
        #pragma omp barrier

        #pragma omp single nowait
        {
            FILE *f2 = fopen("vectorneg.bin", "wb");
            for(int i = 0 ; i < N/2 ; i++) printf("%.2f\n", vneg[i]);
            fwrite(vneg, sizeof(double), N/2, f2);
            fclose(f2);
        }

    }

    /**
     * Sumar a todos los elementos de las primeras 250 filas la suma de todos los valores obtenidos en el punto 1 con automatizadores
     */
    #pragma omp parallel num_threads(nhilos) default(none) shared(matriz_or, pos, sumapos, nhilos, elementos, N)
    {

        //sumamos todos los valores positivos en 1;
        #pragma omp for schedule(static, elementos) reduction(+:sumapos)
        for(int i = 0 ; i < N/2 ; i++){
            sumapos += pos[i];
        }

        #pragma omp for schedule(static, elementos) 
        for(int i = 0 ; i < N/4 ; i++){
           for(int j = 0 ; j < N ; j++){
                matriz_or[i][j] += sumapos;
            }
        }
        
    }

    double maximonegativo;
    double* maximosnegativos = (double*)malloc(nhilos*sizeof(double));
    /**
     * Obtener el mayor valor de los obtenidos en el punto 2 sin automatizadores
     */
    #pragma omp parallel num_threads(nhilos) default(none) shared(matriz_or, maximosnegativos, vneg, N, nhilos, elementos, displ, sendcount) private(maximonegativo)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];
        maximonegativo = 0;

        for(int i = inicio ; i < fin; i++){
            if(vneg[i] < 0){
                if(maximonegativo == 0){
                    maximonegativo = vneg[i];
                }else if(vneg[i] > maximonegativo){
                    maximonegativo = vneg[i];
                }
            }
        }
        maximosnegativos[id] = maximonegativo;

        #pragma omp barrier
        
        #pragma omp single nowait
        {   
            double maximo = maximosnegativos[0];
            for(int i = 1 ; i < nhilos ; i++){
                if(maximosnegativos[i] < 0){
                    if(maximo == 0 || maximosnegativos[i] > maximo){
                        maximo = maximosnegativos[i];
                    }
                }
            }
            printf("maximo de los negativos %.2f \n", maximo);
        }
    

    }

    for(int i = 0 ; i < N ; i++) free(matriz_or[i]);
    free(matriz_or);
    free(displ);
    free(sendcount);
    free(pos);
    free(vneg);
    free(maximosnegativos);
    return 0;
}