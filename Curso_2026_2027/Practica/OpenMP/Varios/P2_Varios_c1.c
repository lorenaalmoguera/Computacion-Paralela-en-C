#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

int main(int argc, char* argv[]){
    int n = 4000;
    int nhilos = atoi(argv[1]);
    int ** Mat;
    float **Mfloat;
    int max_global;
    int min_global;

    int max_columna;
    int * max_columna_local = (int*)malloc(n*sizeof(int));
    int * max_fila_vec = (int*)malloc(n*sizeof(int));
    int max_fila;
    int elementos = n / nhilos;
    int resto = n % nhilos;

    Mat = (int**)malloc(n*sizeof(int*));
    for(int i = 0 ; i < n ; i++) Mat[i] = (int*)malloc(n*sizeof(int));
    Mfloat = (float**)malloc(n*sizeof(float*));
    for(int i = 0 ; i < n ; i++) Mfloat[i] = (float*)malloc(n*sizeof(float));

    int* displ = (int*)malloc(nhilos*sizeof(int));
    int* sendcount = (int*)malloc(nhilos*sizeof(int));

    sendcount[0] = elementos+resto;
    displ[0] = 0;
    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = elementos;
        displ[i] = sendcount[i-1] + displ[i-1];
    }
    /////             //////
    /**** CUESTION 1  ****/
    /////            /////
    /**
    * Maximo global de la matriz
    */
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, elementos, Mat, max_global, min_global)
    {         
        #pragma omp master
        {
            FILE * f = fopen("mat.bin", "rb");
            for(int i = 0 ; i < n ; i++) fread(Mat[i], sizeof(int), n, f);
            fclose(f);
            max_global = Mat[0][0];
        }

        #pragma omp barrier

        #pragma omp for schedule(static, elementos) reduction(max: max_global)
        for(int i = 0 ; i < n ; i++){
            for(int j = 0 ; j < n ; j++){
                if(Mat[i][j] > max_global){
                    max_global = Mat[i][j];
                }
            }
        }
    }

    /**
     * Minimo global de la matriz
     */
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, elementos, Mat, max_global, min_global)
    {   
        #pragma omp single
        {
            min_global = max_global;
        }

        #pragma omp for schedule(static, elementos) reduction(min: min_global)
        for(int i = 0 ; i < n ; i++){
            for(int j = 0 ; j < n ; j++){
                if(Mat[i][j] < min_global){
                    min_global = Mat[i][j];
                }
            }
        }
    }
    
    /**
     * Maximo de cada columna sin automatizadores
     */
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, Mat, displ, sendcount, max_columna_local) private(max_columna)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];    

        for(int j = inicio ; j < fin ; j++){
            max_columna = Mat[0][j];
            for(int i = 1 ; i < n ; i++){
                if(Mat[i][j] > max_columna) max_columna = Mat[i][j];
            }

            max_columna_local[j] = max_columna;
        }

    }

    /**
     * Maximo de cada fila con automatizadores
     */
    #pragma omp parallel num_threads(nhilos) default(none) shared(n, elementos, Mat, max_fila_vec) private(max_fila)
    {   
        #pragma omp for schedule(static, elementos)
        for(int i = 0 ; i < n ; i++){
            max_fila = Mat[i][0];
            for(int j = 0 ; j < n ; j++){
                if(Mat[i][j] > max_fila) max_fila = Mat[i][j];
            }
            max_fila_vec[i] = max_fila;
            
        }
    }

    /**
    * Obtener una nueva matriz de valores de tipo float mediante la siguiente expression
    */
   #pragma omp parallel num_threads(nhilos) default(none) shared(n, nhilos, elementos, Mat, Mfloat, max_fila_vec, max_columna_local)
   {    
        #pragma omp for schedule(static, elementos)
        for(int i = 0 ; i < n ; i++){
            for(int j = 0 ; j < n ; j++){
                int mayor; 
                if(max_fila_vec[i] > max_columna_local[j]){
                    mayor = max_fila_vec[i];
                }else{
                    mayor = max_columna_local[j];
                }

                Mfloat[i][j] = (float)Mat[i][j] / mayor;
            }
        }
   }

    for(int i = 0 ; i < n ; i++){
        free(Mat[i]);
        free(Mfloat[i]);
    }
    free(Mat);
    free(Mfloat);
    free(sendcount);
    free(displ);
    free(max_columna_local);
    free(max_fila_vec);

    return 0;
}