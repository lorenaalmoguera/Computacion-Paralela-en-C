#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <omp.h>

int main(int argc, char* argv[]){
    

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);
    int r = atoi(argv[3]);

    float *x = (float*)malloc(n*sizeof(float));
    float *x_f = (float*)malloc(n*sizeof(float));
    float **m = (float**)malloc(n*sizeof(float*));
    float suma_local;
    for(int i = 0 ; i < n ; i++){
        m[i] = (float*)malloc(n*sizeof(float));
    }
    float * maximos = (float*)malloc(r*sizeof(float));
    float maximo_global = 0;

    int elementos = n / nhilos;

    #pragma omp parallel num_threads(nhilos) default(none) shared(nhilos, n, r, maximos, x, x_f, m, maximo_global, elementos) private(suma_local)
    {
        #pragma omp master
        {
            FILE *f = fopen("datos.bin", "rb");
            fread(x, sizeof(float), n, f);
            for(int i = 0 ; i < n ; i++){
                fread(m[i], sizeof(float), n, f);
            }
            fclose(f);
        }
        #pragma omp barrier

        //int id = omp_get_thread_num();
    

        for(int k = 0 ; k < r ; k++){
            #pragma omp for schedule(static, elementos)
            for(int i = 0 ; i < n ; i++){
                if(x[i] < 0){
                    x_f[i] = -x[i];
                }else{
                    x_f[i] = x[i];
                }
            }


            #pragma omp single
            {
                maximo_global = 0;
            }

            #pragma omp for schedule(static, elementos) reduction(max:maximo_global)
            for(int i = 0; i < n ; i++){
                if(x_f[i] > maximo_global){
                    maximo_global = x_f[i];
                }
            }

            #pragma omp single nowait
            {
                maximos[k] = maximo_global;
            }

            #pragma omp for schedule(static, elementos)
                
            for(int i = 0 ; i < n ; i++){
                suma_local = 0;
                for(int j = 0 ; j < n ; j++){
                    suma_local += m[i][j] * x[j];
                }
                x_f[i] = suma_local / maximo_global;
            }


            #pragma omp for schedule(static, elementos)
            for(int i = 0 ; i < n ; i++){
                x[i] = x_f[i];
            }
        }

        #pragma omp single
        {
            FILE *f2 = fopen("resultado.bin", "wb");
            fwrite(x_f, sizeof(float), n, f2);
            fclose(f2);

            FILE *f3 = fopen("maximos.txt", "w");
            for(int i = 0 ; i < r ; i++){
                fprintf(f3,"%.2f\n", maximos[i]);
            }
            fclose(f3);
        }
    }

        for(int i = 0 ; i < n ; i++){
            free(m[i]);
        }
        free(m);
        free(x);
        free(x_f);
        free(maximos);

    return 0;
}