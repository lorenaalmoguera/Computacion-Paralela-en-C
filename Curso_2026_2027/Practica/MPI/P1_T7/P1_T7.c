/*
# TAREA 7

Se debe desarrollar un código paralelo usando MPI que procesa una imagen de tamaño n
filas x m columnas en la cual cada pixel es un unsigned char de 8 bits.

La imagen está almacenada en formato raw por filas.
La imagen filtrada ha de guardarse en el mismo formato, tarea que hará el proceso 0.

Se aplicará un filtrado de media 3x3 (es equivalente a un proceso de convolución con
matriz).

Los pixeles que no pueden filtrarse se copian de la imagen original a la filtrada.
Las imágenes pueden visualizarse con https://www.photopea.com/
*/


#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>


int main(int argc, char* argv[]){


    int myrank, nproces, rango_resto;
    int nfilas, ncol;
    unsigned char ** m = NULL;
    unsigned char ** m_local = NULL;

    char * filename;

    MPI_Init(&argc, &argv);

    MPI_Status status;

    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);


    if(myrank == 0){
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
        rango_resto = atoi(argv[3]);
        filename = argv[4];

        m = (unsigned char**)malloc(nfilas * sizeof(unsigned char*));
        for(int i = 0 ; i < nfilas ; i++) m[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));


        FILE *f = fopen(filename, "rb");

        for(int i = 0 ; i < nfilas ; i++) fread(m[i], sizeof(unsigned char), ncol, f);

        fclose(f);
    }

    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&rango_resto, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int filas_base = nfilas / nproces;
    int resto = nfilas % nproces;
    int filas;
    if(myrank == rango_resto){
        filas = filas_base + resto;
    }else{
        filas = filas_base;
    }

    int primera_local = 0;
    int filas_locales = filas;

    /* Añadir filas vecinas solo cuando hay varios bloques con datos.
       Si toda la imagen queda en un bloque, basta con sus filas propias. */
    if(nproces > 1 && filas_base > 0){
        if(myrank == 0){
            filas_locales += 1;
        }else if(myrank == nproces - 1){
            primera_local = 1;
            filas_locales += 1;
        }else{
            primera_local = 1;
            filas_locales += 2;
        }
    }
  

    m_local = (unsigned char**)malloc(filas_locales * sizeof(unsigned char*));
    for(int i = 0; i < filas_locales; i++){
        m_local[i] = (unsigned char*)malloc(ncol * sizeof(unsigned char));
    }

    if(myrank == 0){

        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m_local[primera_local + i][j] = m[i][j];
            }
        }
        
        if(filas_base > 0 && myrank < nproces - 1){
            for(int j = 0; j < ncol; j++){
                m_local[primera_local + filas][j] = m[filas][j];
            }
        }

        int inicio = filas;
        int cantidad;
        for(int destino = 1 ; destino < nproces ; destino++){
            
            if(destino == rango_resto){
                cantidad = filas_base + resto;
            }else{
                cantidad = filas_base;
            }

            for(int j = 0 ; j < cantidad ; j++){
                MPI_Send(m[inicio + j], ncol, MPI_UNSIGNED_CHAR, destino, 10, MPI_COMM_WORLD);
            }
            
            /* Las vecinas son filas reales justo fuera del bloque. */
            if(filas_base > 0){
                MPI_Send(m[inicio - 1], ncol, MPI_UNSIGNED_CHAR, destino, 16, MPI_COMM_WORLD);
            }
            if(filas_base > 0 && destino < nproces - 1){
                MPI_Send(m[inicio + cantidad], ncol, MPI_UNSIGNED_CHAR, destino, 15, MPI_COMM_WORLD);
            }
            inicio += cantidad;
        }

    }else{
        /* 1. Recibir las filas propias. */
        for(int i = 0 ; i < filas ; i++){
            MPI_Recv(m_local[primera_local + i], ncol, MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, &status);
        }

        /* 2. Si el reparto tiene varias filas de bloque, recibir la de arriba. */
        if(filas_base > 0){
            MPI_Recv(m_local[0], ncol, MPI_UNSIGNED_CHAR, 0, 16, MPI_COMM_WORLD, &status);
        }

        /* 3. Si además no soy el último rango, recibir la de abajo. */
        if(filas_base > 0 && myrank < nproces - 1){
            MPI_Recv(m_local[primera_local + filas], ncol, MPI_UNSIGNED_CHAR, 0, 15, MPI_COMM_WORLD, &status);
        }
    }


    /* Aquí irá el filtro local. Procesar las filas propias desde primera_local hasta primera_local + filas - 1. */

    unsigned char **m_filtrada = (unsigned char**)malloc(filas * sizeof(unsigned char*));
    for(int i = 0; i < filas; i++){
        m_filtrada[i] = (unsigned char*)malloc(ncol * sizeof(unsigned char));
    }


    for(int i = primera_local ; i < primera_local + filas ; i++){
        int fila_resultado = i-primera_local;
        for(int j = 0 ; j < ncol ; j++){
                

            if(i == 0 || i == filas_locales-1 || j == 0 || j == ncol-1){
                m_filtrada[fila_resultado][j] = m_local[i][j];
            }else{
                int arriba_izq = m_local[i-1][j-1];
                int arriba_cen = m_local[i-1][j];
                int arriba_der = m_local[i-1][j+1];
                int izq = m_local[i][j-1];
                int centro = m_local[i][j];
                int der = m_local[i][j+1];
                int abajo_izq = m_local[i+1][j-1];
                int abajo_cen = m_local[i+1][j];
                int abajo_der = m_local[i+1][j+1];
            
                int suma = arriba_izq + arriba_cen + arriba_der + izq + centro + der + abajo_izq + abajo_cen + abajo_der;
                m_filtrada[fila_resultado][j] = suma / 9;
            }
                
        }
    }
 
    if(myrank == 0){
        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m[i][j] = m_filtrada[i][j];
            }
        }


        int inicio = filas;
        for(int destino = 1 ; destino < nproces ; destino++){
            int cantidad = filas_base;
            if(destino == rango_resto) cantidad += resto;

            for(int i = 0 ; i < cantidad ; i++){
                MPI_Recv(m[inicio + i], ncol, MPI_UNSIGNED_CHAR, destino, 20, MPI_COMM_WORLD, &status);
            }
            inicio += cantidad;

        }
    }else{

        for(int i = 0 ; i < filas ; i++){
            MPI_Send(m_filtrada[i], ncol, MPI_UNSIGNED_CHAR, 0, 20, MPI_COMM_WORLD);
        }
    }


    if(myrank == 0){

        FILE * f = fopen("resultado.raw", "wb");
        for(int i = 0 ; i < nfilas;  i++){
            fwrite(m[i], sizeof(unsigned char), ncol, f);
        }
        fclose(f);
    }

    if(myrank == 0){
        for(int i = 0 ; i < nfilas ; i++) free(m[i]);
        free(m);
    }
    
    for(int i = 0 ; i < filas_locales ; i++) free(m_local[i]);
    free(m_local);

    for(int i = 0 ; i < filas ; i++) free(m_filtrada[i]);
    free(m_filtrada);

    MPI_Finalize();

    return 0;
}
