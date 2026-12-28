#include <stdlib.h>
#include <stdio.h>
#include <omp.h>

int main(int argc, char* argv[]){
    int nhilos = atoi(argv[1]);
    int N = atoi(argv[2]);
    double w = atof(argv[3]);
    int r = atoi(argv[4]);
    double * x = (double*)malloc(N*sizeof(double));
    double * x_f = (double*)malloc(N*sizeof(double));
    double marim = 0;

    int elementos = N / nhilos;

    #pragma omp parallel num_threads(nhilos) shared(nhilos, N, w, x, x_f, r, marim, elementos)
    {
        #pragma omp master
        {
            FILE * f = fopen("vector.bin", "rb");
            
            fread(x, sizeof(double), N, f);
            
            fclose(f);
        }

        #pragma omp barrier
        
        //#pragma omp for schedule(static, elemento)
        for(int k = 0 ; k < r ; k++){
            
            #pragma omp single
            {
                marim = 0;
            }

            #pragma omp for schedule(static, elementos) reduction(+:marim)
            for(int i = 0 ; i < N ; i++){
                marim += x[i];
            }

            #pragma omp single
            {
                marim = marim / N;
            }

            #pragma omp for schedule(static, elementos)
            for(int i = 0 ; i < N ; i++){
                x_f[i] = (1-w)*x[i] + w*(marim-x[i]);
            }

            #pragma omp for schedule(static, elementos)
            for(int i = 0 ; i < N ; i++){
                x[i] = x_f[i];
            }
        }

    }
    
    free(x);
    free(x_f);
    return 0;

}