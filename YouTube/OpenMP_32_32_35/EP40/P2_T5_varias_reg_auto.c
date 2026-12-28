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

    FILE *f = fopen("vector.bin", "rb");
    fread(x, sizeof(double), N, f);
    fclose(f);

    int elementos = N / nhilos;
    for(int k = 0 ; k < r ; k++){
        marim = 0;

        // Primera región: sumar los elementos del vector actual.
        #pragma omp parallel num_threads(nhilos) default(none) shared(x, N, marim, elementos)
        {
            #pragma omp for schedule(static, elementos) reduction(+:marim)
            for(int i = 0 ; i < N ; i++){
                marim += x[i];
            }
        }

        marim = marim / N;

        // Segunda región: transformar el vector y preparar la siguiente iteración.
        #pragma omp parallel num_threads(nhilos) default(none) shared(x, x_f, N, w, marim, elementos)
        {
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
