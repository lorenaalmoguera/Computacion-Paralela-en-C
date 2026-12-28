#include <stdlib.h>
#include <stdio.h>
#include <omp.h>

int main(int argc, char* argv[]){
    int nhilos = atoi(argv[1]);
    int N = atoi(argv[2]);
    double w = atof(argv[3]);
    int r = atoi(argv[4]);
    double marim;
    double suma_local;

    double * x = (double*)malloc(N*sizeof(double));
    int elementos = N / nhilos;
    int resto = N % nhilos;

    int * displ = (int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));
    double * sumasp =(double*)malloc(nhilos*sizeof(double));

    displ[0] = 0;
    sendcount[0] = elementos + resto;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = sendcount[i-1] + displ[i-1];
    }


    FILE * f = fopen("vector.bin", "rb");
    fread(x, sizeof(double), N, f);
    fclose(f);


    for(int k = 0 ; k < r ; k++){
        #pragma omp parallel num_threads(nhilos) default(none) shared(N, nhilos, sumasp, sendcount, displ, marim, x) private(suma_local)
        {
                    
            int id = omp_get_thread_num();
            int inicio = displ[id];
            int fin = displ[id] + sendcount[id];

            suma_local = 0;
            for(int i = inicio ; i < fin ; i++){
                suma_local += x[i];
            }
            sumasp[id] = suma_local;

            #pragma omp barrier

            #pragma omp single nowait
            {
                marim = 0;
                for(int i = 0 ; i < nhilos ; i++){
                    marim += sumasp[i];
                }
                marim = marim / N;
            }

        }

        #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, w, r, sendcount, displ, marim, x)
        {
            int id = omp_get_thread_num();
            int inicio = displ[id];
            int fin = displ[id] + sendcount[id];
            for(int i = inicio ; i < fin ; i++){
                x[i] = (1-w)*x[i] + w*(marim-x[i]);
            }
        }
    }
        
    for(int i = 0 ; i < N ; i++){
        printf("x[%d] = %.4f\n", i, x[i]);
    }
    free(x);
    free(displ);
    free(sendcount);
    free(sumasp);
}