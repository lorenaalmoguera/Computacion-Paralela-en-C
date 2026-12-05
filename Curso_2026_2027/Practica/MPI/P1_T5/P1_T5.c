/*
Se debe desarrollar un programa paralelo usando **MPI** que procese una imagen de **n filas × m columnas**. Cada píxel es un `unsigned char` de **8 bits**.

La imagen de entrada está almacenada en **formato RAW por filas**. El **proceso 0** debe guardar la imagen filtrada en el mismo formato.

Se aplica un **filtro gaussiano horizontal de 1 × 5** con pesos `[1, 4, 6, 4, 1]`. Los píxeles que no se pueden filtrar se copian de la imagen original a la imagen filtrada.

Las imágenes se pueden visualizar en [Photopea](https://www.photopea.com/).
*/

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <time.h>

int main(int argc, char* argv[]){

    int nproces, myrank;
    int nfilas, ncol;
    char *filename;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);
    MPI_Status status;


    unsigned char **m = NULL;
    unsigned char **m_local = NULL;


    if(myrank == 0){

        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
        filename = argv[3];
        m = (unsigned char**)malloc(nfilas*sizeof(unsigned char*));
        for(int i = 0 ; i < nfilas ; i++){
            m[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));
        }

        FILE * f = fopen(filename, "rb");
        for(int i = 0 ; i < nfilas ; i++){
            fread(m[i],sizeof(unsigned char), ncol, f);
        }
        fclose(f);

    }

    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int filasbase = nfilas / nproces;
    int filas = filasbase;
    int resto = nfilas % nproces;
    if(myrank == 0) filas += resto;

    m_local = (unsigned char**)malloc(filas*sizeof(unsigned char*));
    for(int i = 0 ; i < filas ; i++) m_local[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));

    if(myrank == 0){

        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m_local[i][j] = m[i][j];
            }
        }

        int inicio = filas;
        for(int i = 1 ; i < nproces ; i++){
            for(int j = 0 ; j < filasbase; j++){
                MPI_Send(m[inicio + j], ncol, MPI_UNSIGNED_CHAR, i, 10, MPI_COMM_WORLD);
            }
            inicio += filasbase;
        }

    }else{
        for(int i = 0 ; i < filas ; i++){
            MPI_Recv(m_local[i], ncol, MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, &status);
        }
        
    }
    

    
    // Con menos de cinco columnas se conserva la fila completa.
    // La comprobación precede a la lectura de las columnas 0 y 1.
    if (ncol >= 5) {
        for(int i = 0 ; i < filas ; i++){
            int suma = 0;
            unsigned char izq2 = m_local[i][0];
            unsigned char izq1 = m_local[i][1];
            for(int j = 2 ; j < ncol-2 ; j++){
                unsigned char centro = m_local[i][j];
                suma = izq2 + 4 * izq1 + 6 * centro + 4 * m_local[i][j + 1] + m_local[i][j + 2];
                // Al avanzar, el centro original pasa a ser el vecino izquierdo.
                m_local[i][j] = suma / 16;
                izq2 = izq1;
                izq1 = centro;
            }
        }
    }

    if(myrank == 0){


        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m[i][j] = m_local[i][j];
            }
        }

        int inicio = filas;

        for(int i = 1 ; i < nproces ; i++){
            for(int j = 0 ; j < filasbase ; j++){
                MPI_Recv(m[inicio + j], ncol, MPI_UNSIGNED_CHAR, i, 11, MPI_COMM_WORLD, &status);
            }
            inicio += filasbase;
        }

        FILE * f2 = fopen("resultado.raw", "wb");
        for(int i = 0 ; i < nfilas ; i++){
            fwrite(m[i],sizeof(unsigned char), ncol, f2);
        }
        fclose(f2);

    }else{
        for(int i = 0 ; i < filas ; i++){
            MPI_Send(m_local[i], ncol, MPI_UNSIGNED_CHAR, 0, 11, MPI_COMM_WORLD);
        }
    }


    if(myrank == 0){
        for(int i = 0 ; i < nfilas ; i++) free(m[i]);
        free(m);
    }
    
    for(int i = 0 ; i < filas ; i++) free(m_local[i]);
    free(m_local);
    
    MPI_Finalize();
    
    
    return 0;
}