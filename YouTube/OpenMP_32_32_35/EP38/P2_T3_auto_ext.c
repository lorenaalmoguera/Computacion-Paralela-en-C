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

    int nfilas = n / nhilos;

    #pragma omp parallel num_threads(nhilos) default(none) shared(m, resultado, n, conv, nfilas)
    {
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

                resultado[i][j] = conv*(
                    m[arriba][izquierda] * 1 + 2 * m[arriba][j] + 1 * m[arriba][derecha]
                    + 2*m[i][izquierda] + 4*m[i][j] + 2*m[i][derecha]
                    + 1*m[abajo][izquierda] + 2*m[abajo][j] + 1 * m[abajo][derecha]
                );
            }
        }

        #pragma omp master
        {
            FILE *f2 = fopen("resultado_auto.raw", "wb");
            for(int i = 0 ; i < n ; i++) fwrite(resultado[i], sizeof(unsigned char), n, f2);
            fclose(f2);
        }
    }

    for(int i = 0 ; i < n ; i++){
        free(m[i]);
        free(resultado[i]);
    }
    free(m);
    free(resultado);

    return 0;
}