#include <stdlib.h>
#include <stdio.h>
#include <omp.h>

int main(int argc, char* argv[]){
    int nhilos = atoi(argv[1]);
    int N = atoi(argv[2]);
    double w = atof(argv[3]);
    int r = atoi(argv[4]);

    double *x = (double*)malloc(N*sizeof(double));
    double *x_f = (double*)malloc(N*sizeof(double));

    double marim = 0;

    int elementos = N / nhilos;
    int resto = N % nhilos;

    int *sendcount = (int*)malloc(nhilos*sizeof(int));
    int *displ = (int*)malloc(nhilos*sizeof(int));
    double * sumas = (double*)malloc(nhilos*sizeof(double));

    sendcount[0] = elementos + resto;
    displ[0] = 0;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = displ[i-1] + sendcount[i-1];
    }


    FILE *f = fopen("vector.bin", "rb");
    fread(x, sizeof(double), N, f);
    fclose(f);

    for(int k = 0 ; k < r ; k++){
        #pragma omp parallel num_threads(nhilos) default(none) shared(N, nhilos, sumas, sendcount, displ, marim, x)
        {
            int id = omp_get_thread_num();
            int inicio = displ[id];
            int fin = displ[id] + sendcount[id];      
            double suma_local = 0;

            for(int i = inicio ; i < fin ; i++){
                suma_local += x[i];
            }
            sumas[id] = suma_local;
            
            #pragma omp barrier

            #pragma omp single nowait
            {
                marim = 0;
                for(int i = 0 ; i < nhilos ; i++){
                    marim += sumas[i];

                }
                marim = marim / N;
            }
        }
        
        #pragma omp parallel num_threads(nhilos) default(none) shared(N, nhilos, w, sendcount, displ, marim, x, x_f)
        {
            
            int id = omp_get_thread_num();
            int inicio = displ[id];
            int fin = displ[id] + sendcount[id];
            for(int i = inicio ; i < fin ; i++){
                x_f[i] = (1-w)*x[i] + w*(marim-x[i]);
            }

            for(int i = inicio ; i < fin ; i++){
                x[i] = x_f[i];
            }
            
        }
    }

    free(x);
    free(x_f);
    free(displ);
    free(sendcount);
    free(sumas);

    return 0;

}