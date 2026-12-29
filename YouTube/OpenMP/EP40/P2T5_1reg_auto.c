#include <stdlib.h>
#include <stdio.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int N = atoi(argv[2]);
    double w = atof(argv[3]);
    int r = atoi(argv[4]);
    double marim;

    double * x = (double*)malloc(N*sizeof(double));
    int elementos = N / nhilos;



    #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, N, w, r, x, elementos, marim)
    {

        #pragma omp master
        {
            FILE * f = fopen("vector.bin", "rb");
            fread(x, sizeof(double), N, f);
            fclose(f);
        }
        #pragma omp barrier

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
                x[i] = (1-w)*x[i] + w*(marim-x[i]);
            }
        }

    }

    for(int i = 0 ; i < N ; i++){
        printf("x[%d] = %.4f\n", i, x[i]);
    }
    free(x);

    return 0;
}