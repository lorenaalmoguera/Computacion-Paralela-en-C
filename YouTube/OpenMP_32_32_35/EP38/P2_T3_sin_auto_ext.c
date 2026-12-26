#include <stdlib.h>
#include <stdio.h>
#include <omp.h>

int main(int argc, char* argv[]){

    int nhilos = atoi(argv[1]);
    int n = atoi(argv[2]);

    unsigned char ** m = NULL;
    unsigned char ** m_parcial = NULL;

    double conv = 1.0 / 16.0;

    int * displ = (int*)malloc(nhilos*sizeof(int));
    int * sendcount = (int*)malloc(nhilos*sizeof(int));

    int nfilas = n / nhilos;
    int resto = n % nhilos;

    sendcount[0] = nfilas + resto;
    displ[0] = 0;

    for(int i = 1 ; i < nhilos ; i++){
        sendcount[i] = nfilas;
        displ[i] = sendcount[i-1] + displ[i-1];
    }

    m = (unsigned char**)malloc(n*sizeof(unsigned char*));
    for(int i = 0 ; i < n ; i++){
        m[i] = (unsigned char*)malloc(n*sizeof(unsigned char));
    }

    FILE * f = fopen("lena512x512.raw", "rb");
    for(int i = 0 ; i < n ; i++){
        fread(m[i], sizeof(unsigned char), n, f);
    }
    fclose(f);


    #pragma omp parallel num_threads(nhilos) shared(n, nhilos, m, sendcount, displ, conv) private(m_parcial)
    {
        int id = omp_get_thread_num();
        int inicio = displ[id];
        int fin = displ[id] + sendcount[id];

        m_parcial = (unsigned char**)malloc(sendcount[id]*sizeof(unsigned char*));
        for(int i = 0 ; i < sendcount[id] ; i++) m_parcial[i] = (unsigned char*)malloc(n*sizeof(unsigned char));

        for(int i = inicio ; i < fin ; i++){
            for(int j = 0 ; j < n ; j++){
                int arriba = i-1;
                int abajo = i+1;
                int izquierda = j-1;
                int derecha = j+1;

                if(i == 0) arriba = 0;
                if(i == n-1) abajo = n-1;
                if(j == 0) izquierda = 0;
                if(j == n-1) derecha = n-1;

                m_parcial[i-inicio][j] = conv*(
                    m[arriba][izquierda] * 1 + 2 * m[arriba][j] + 1 * m[arriba][derecha]
                    + 2*m[i][izquierda] + 4*m[i][j] + 2*m[i][derecha]
                    + 1*m[abajo][izquierda] + 2*m[abajo][j] + 1 * m[abajo][derecha]
                );

            }
        }

        #pragma omp barrier

        for(int i = inicio ; i < fin ; i++){
            for(int j = 0; j < n ; j++){
                m[i][j] = m_parcial[i-inicio][j];
            }
        }

        #pragma omp barrier

        for(int i = 0 ; i < sendcount[id] ; i++){
            free(m_parcial[i]);
        }
        free(m_parcial);

        #pragma omp master
        {
            FILE * f2 = fopen("resultado.raw", "wb");
            for(int i = 0 ; i < n ; i++){
                fwrite(m[i], sizeof(unsigned char), n , f2);
            }
            fclose(f2);
        }

    }


    free(displ);
    free(sendcount);
    for(int i = 0; i < n ; i++) free(m[i]);
    free(m);

    return 0;
}