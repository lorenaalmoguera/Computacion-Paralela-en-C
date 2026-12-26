#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);
    double conv = 1.0 / 16.0;

    unsigned char **m = (unsigned char**)malloc(n*sizeof(unsigned char*));
    unsigned char **resultado = (unsigned char**)malloc(n*sizeof(unsigned char*));

    for(int i = 0 ; i < n ; i++){
        m[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
        resultado[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
    }

    FILE *f = fopen("lena512x512.raw", "rb");
    for(int i = 0 ; i < n ; i++){
        fread(m[i], sizeof(unsigned char), n, f);
    }
    fclose(f);

    #pragma omp parallel num_threads(nhilos) default(none) shared(m, resultado, n, conv)
    {
        // OpenMP reparte las filas. Cada hilo escribe en las filas que recibe.
        #pragma omp for schedule(static)
        for(int i = 0 ; i < n ; i++){
            for(int j = 0 ; j < n ; j++){
                if(i == 0 || i == n-1 || j == 0 || j == n-1){
                    resultado[i][j] = m[i][j];
                }
                else{
                    resultado[i][j] = conv * (
                        m[i-1][j-1] + 2*m[i-1][j] + m[i-1][j+1] +
                        2*m[i][j-1] + 4*m[i][j] + 2*m[i][j+1] +
                        m[i+1][j-1] + 2*m[i+1][j] + m[i+1][j+1]
                    );
                }
            }
        }
    }

    FILE *f2 = fopen("resultado_auto.raw", "wb");
    for(int i = 0 ; i < n ; i++){
        fwrite(resultado[i], sizeof(unsigned char), n, f2);
    }
    fclose(f2);

    for(int i = 0 ; i < n ; i++){
        free(m[i]);
        free(resultado[i]);
    }
    free(m);
    free(resultado);
    return 0;
}
