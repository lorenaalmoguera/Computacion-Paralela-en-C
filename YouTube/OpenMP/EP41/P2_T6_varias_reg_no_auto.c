#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <omp.h>

int main(int argc, char* argv[]){
    

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);
    int r = atoi(argv[3]);
    int k;

    float *x = (float*)malloc(n*sizeof(float));
    float *x_f = (float*)malloc(n*sizeof(float));
    float **m = (float**)malloc(n*sizeof(float*));
    float suma_local;
    for(int i = 0 ; i < n ; i++){
        m[i] = (float*)malloc(n*sizeof(float));
    }
    float * maximos = (float*)malloc(r*sizeof(float));
    float * maximos_locales = (float*)malloc(nhilos*sizeof(float));
    int * displ = (int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));

    float maximo_global = 0;
    float maximo_local;

    int elementos = n / nhilos;
    int resto = n % nhilos;
    sendcount[0] = elementos + resto;
    displ[0] = 0;
    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = sendcount[i-1] + displ[i-1];
    }


    FILE *f = fopen("datos.bin", "rb");
    fread(x, sizeof(float), n, f);
    for(int i = 0 ; i < n ; i++){
        fread(m[i], sizeof(float), n, f);
    }
    fclose(f);


        for(k = 0 ; k < r ; k++){
            #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, sendcount, displ, n, r, maximos, maximos_locales, x, x_f, m, maximo_global, elementos, k) private(maximo_local)
            {

                int id = omp_get_thread_num();
                int inicio = displ[id];
                int fin = displ[id] + sendcount[id];

                for(int i = inicio ; i < fin ; i++){
                    if(x[i] < 0){
                        x_f[i] = -x[i];
                    }else{
                        x_f[i] = x[i];
                    }
                }

                maximo_local = 0;
                for(int i = inicio; i < fin ; i++){
                    if(x_f[i] > maximo_local){
                        maximo_local = x_f[i];
                    }
                }
            
                maximos_locales[id] = maximo_local;

                #pragma omp barrier

                #pragma omp single nowait
                {
                    maximo_global = 0;
                    for(int i = 0 ; i < nhilos ; i++){
                        if(maximos_locales[i] > maximo_global){
                            maximo_global = maximos_locales[i];
                        }
                    }
                    maximos[k] = maximo_global;
                }
            }

            #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, sendcount, displ, n, r, maximos, x, x_f, m, maximo_global, elementos) private(suma_local)
            {
            
                int id = omp_get_thread_num();
                int inicio = displ[id];
                int fin = displ[id] + sendcount[id];

                for(int i = inicio ; i < fin ; i++){
                    suma_local = 0;
                    for(int j = 0 ; j < n ; j++){
                        suma_local += m[i][j] * x[j];
                    }
                    x_f[i] = suma_local / maximo_global;
                }

                #pragma omp barrier

                for(int i = inicio ; i < fin ; i++){
                    x[i] = x_f[i];
                }
            }
        }
    
        FILE *f2 = fopen("resultado.bin", "wb");
        fwrite(x_f, sizeof(float), n, f2);
        fclose(f2);

        FILE *f3 = fopen("maximos.txt", "w");
        for(int i = 0 ; i < r ; i++){
            fprintf(f3,"%.2f\n", maximos[i]);
        }
        fclose(f3);

        for(int i = 0 ; i < n ; i++){
            free(m[i]);
        }

        free(m);
        free(x);
        free(x_f);
        free(maximos);
        free(maximos_locales);
        free(displ);
        free(sendcount);

    return 0;
}