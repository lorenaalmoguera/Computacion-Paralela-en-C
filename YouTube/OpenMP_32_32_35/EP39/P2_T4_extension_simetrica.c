#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int n = 512;

    double mpond = 1.0 / 16.0;
    double marim = 1.0 / 9.0;


    unsigned char **O = (unsigned char**)malloc(n*sizeof(unsigned char*));
    unsigned char **P = (unsigned char**)malloc(n*sizeof(unsigned char*));
    unsigned char **M = (unsigned char**)malloc(n*sizeof(unsigned char*));

    for(int i = 0 ; i < n ; i++){
        O[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
        P[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
        M[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
    }

    int nfilas = n / nhilos;

    #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, nfilas, n, O, P, M, mpond, marim)
    {
        #pragma omp master
        {
            FILE * f = fopen("lena512x512.raw", "rb");
            for(int i = 0 ; i < n ; i++){
                fread(O[i], sizeof(unsigned char), n, f);
            }
            fclose(f);
        }

        #pragma omp barrier



        #pragma omp for schedule(static, nfilas)
        for(int i = 0 ; i < n ; i++){
            for(int j = 0 ; j < n ; j++){
               int arriba = i-1;
                int abajo = i+1;
                int izquierda = j-1;
                int derecha = j+1;

                if(i == 0) arriba = 0;
                if(i == n-1) abajo = n-1;
                if(j == 0) izquierda = 0;
                if(j == n-1) derecha = n-1;

                P[i][j] = mpond * (1*O[arriba][izquierda]+2*O[arriba][j]+1*O[arriba][derecha]
                + 2*O[i][izquierda] + 4* O[i][j] + 2*O[i][derecha]
                + 1*O[abajo][izquierda] + O[abajo][j]*2 + O[abajo][derecha]*1);
                
                M[i][j] = marim * (O[arriba][izquierda]+O[arriba][j]+O[arriba][derecha]
                + O[i][izquierda] + O[i][j] + O[i][derecha]
                + O[abajo][izquierda] + O[abajo][j] + O[abajo][derecha]);
                
            }
        }
    }

    int * hist_O = (int*)malloc(256*sizeof(int));
    int * hist_M = (int*)malloc(256*sizeof(int));
    int * hist_P = (int*)malloc(256*sizeof(int));

    for(int i = 0 ; i < 256 ; i++){
        hist_O[i] = 0;
        hist_M[i] = 0;
        hist_P[i] = 0;
    }

    int * local_O;
    int * local_M;
    int * local_P;


    double Dp = 0.0;
    double Dm = 0.0;
    
    #pragma omp parallel num_threads(nhilos) default(none) shared(nfilas, n, nhilos, O, M, P, hist_O, hist_M, hist_P, Dp, Dm) private(local_O, local_M, local_P)
    {   

        local_O = (int*)malloc(256*sizeof(int));
        local_M = (int*)malloc(256*sizeof(int));
        local_P = (int*)malloc(256*sizeof(int));

        int id = omp_get_thread_num();
        int inicio = id * nfilas;
        int fin = inicio + nfilas;
        if(id == nhilos-1){
            fin = n;
        }

        for(int i = 0 ; i < 256 ; i++){
            local_O[i] = 0;
            local_M[i] = 0;
            local_P[i] = 0;
        }

        for(int i = inicio ; i < fin ; i++){
            for(int j = 0 ; j < n ; j++){
                local_O[O[i][j]]++;
                local_M[M[i][j]]++;
                local_P[P[i][j]]++;
            }
        }

        #pragma omp critical
        {
            for(int i = 0 ;  i < 256 ; i++){
                hist_O[i] += local_O[i];
                hist_M[i] += local_M[i];
                hist_P[i] += local_P[i];
            }
        }

        #pragma omp barrier

    
        #pragma omp for schedule(static) reduction(+:Dp,Dm)
        for(int i = 0 ; i < 256 ; i++){
            double dif_P = hist_O[i] - hist_P[i];
            double dif_M = hist_O[i] - hist_M[i];

            Dp += dif_P* dif_P;
            Dm += dif_M * dif_M;
        }

        #pragma omp single
        {
            Dp = sqrt(Dp);
            Dm = sqrt(Dm);

            printf("Distancia media ponderada: %.2f\n", Dp);
            printf("Distancia media aritmetica: %.2f\n", Dm);

            if(Dp > Dm){
                printf("La media ponderada produce mayor diferencia\n");
            }
            else if(Dm > Dp){
                printf("La media aritmetica produce mayor diferencia\n");
            }
            else{
                printf("Ambos filtrados producen la misma distancia\n");
            }
        }

        free(local_M);
        free(local_O);
        free(local_P);
        
    }

    for(int i = 0 ; i < n ; i++){
        free(M[i]);
        free(O[i]);
        free(P[i]);
    }

    free(M);
    free(O);
    free(P);
    free(hist_M);
    free(hist_O);
    free(hist_P);

    return 0;
}