/*
# TAREA 8

Se debe desarrollar un código paralelo usando MPI que procesa una imagen de tamaño n
filas x m columnas en la cual cada pixel es un unsigned char de 8 bits.

La imagen está almacenada en formato raw por filas.
La imagen filtrada ha de guardarse en el mismo formato, tarea que hará el proceso 0.

Se aplicará un filtrado de media 3x3 (es equivalente a un proceso de convolución con
matriz ¿?).

Se filtran TODOS los pixeles aplicando extensión simétrica.

Las imágenes pueden visualizarse con https://www.photopea.com/
*/

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

int main(int argc, char* argv[]){

    int nproces, myrank;
    int nfilas, ncol;
    int rango_resto;
    char *filename;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    MPI_Status status;

    unsigned char ** m = NULL;
    unsigned char ** m_local = NULL;
    unsigned char ** m_r = NULL;

    if(myrank == 0){
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
        rango_resto = atoi(argv[3]);
        filename = argv[4];

        m_r = (unsigned char **)malloc(nfilas*sizeof(unsigned char*));
        for(int i = 0 ; i < nfilas; i++) m_r[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));

        m = (unsigned char**)malloc((nfilas+2)*sizeof(unsigned char*));
        for(int i = 0 ; i < nfilas+2;i++) m[i] = (unsigned char*)malloc((ncol+2)*sizeof(unsigned char));

        FILE * f = fopen(filename, "rb");

        for(int i = 1 ; i <= nfilas ; i++){
            fread(&m[i][1], sizeof(unsigned char), ncol, f);
        }

        fclose(f);

        for(int i = 1 ; i <= nfilas ; i++){
            m[i][0] = m[i][1];
            m[i][ncol + 1] = m[i][ncol];
        }

        for(int col = 0  ; col < ncol + 2 ; col++){
            m[0][col] = m[1][col];
            m[nfilas + 1][col] = m[nfilas][col];
        }
        
    }

    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&rango_resto, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int filas_base = nfilas / nproces;
    int resto = nfilas % nproces;

    int filas = filas_base;
    if(myrank == rango_resto) filas += resto;


    int primera_local = 1;
    int filas_local = filas + 2;

    m_local = (unsigned char**)malloc(filas_local*sizeof(unsigned char*));
    for(int i = 0 ; i < filas_local ; i++){
        m_local[i] = (unsigned char *)malloc((ncol+2)*sizeof(unsigned char));
    }

    if(myrank == 0){

        for(int i = 0 ; i < filas_local ; i++){
            for(int j = 0 ; j < ncol+2 ; j++){
                m_local[i][j] = m[i][j];
            }
        }


        int inicio = filas + 1;

        for(int destino = 1 ; destino < nproces ; destino++){

            int cantidad = filas_base;
            if(destino == rango_resto) cantidad += resto;

            for(int j = 0 ; j < cantidad ; j++){
                MPI_Send(m[inicio+j], ncol+2, MPI_UNSIGNED_CHAR, destino, 10, MPI_COMM_WORLD);
            }

            if(destino < nproces-1){
                MPI_Send(m[inicio+cantidad], ncol+2, MPI_UNSIGNED_CHAR, destino, 11, MPI_COMM_WORLD);
            }

            MPI_Send(m[inicio-1], ncol+2, MPI_UNSIGNED_CHAR, destino, 12, MPI_COMM_WORLD);

            inicio += cantidad;
        }
    
    }else{
        for(int i = 0 ; i < filas ; i++){
            MPI_Recv(m_local[primera_local + i], ncol + 2, MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, &status);
        }

        int hueco_inferior = primera_local + filas;
        if(myrank < nproces-1){
            MPI_Recv(m_local[hueco_inferior], ncol+2, MPI_UNSIGNED_CHAR, 0, 11, MPI_COMM_WORLD, &status);
        }else{
            for(int j = 0 ; j < ncol +2 ; j++){
                m_local[hueco_inferior][j] = m_local[hueco_inferior-1][j];
            }
        }

        MPI_Recv(m_local[0], ncol+2, MPI_UNSIGNED_CHAR, 0, 12, MPI_COMM_WORLD, &status);
    }


    unsigned char ** m_filtrada = (unsigned char **)malloc(filas*sizeof(unsigned char*));
    for(int i = 0 ; i < filas ; i++) m_filtrada[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));

    for(int i =  primera_local ; i < primera_local + filas ; i++){
        int fila_resultado = i-primera_local;

        for(int j = 1 ; j <= ncol ; j++){
            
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
            m_filtrada[fila_resultado][j-1] = suma / 9;

        }
    }


    if(myrank == 0){

        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m_r[i][j] = m_filtrada[i][j];
            }
        }

        int inicio = filas;

        for(int origen = 1 ; origen < nproces ; origen++){
            int cantidad = filas_base;
            if(origen == rango_resto) cantidad += resto;
            for(int j = 0 ; j < cantidad ; j++){
                MPI_Recv(m_r[inicio+j], ncol, MPI_UNSIGNED_CHAR, origen, 20, MPI_COMM_WORLD, &status);
            }
            inicio += cantidad;
        }

        FILE *f2 = fopen("resultado.raw", "wb");
        for(int i = 0 ; i < nfilas;  i++){
            fwrite(m_r[i], sizeof(unsigned char), ncol, f2);
        }

        fclose(f2);

    }else{
        for(int i = 0 ; i < filas ; i++){
            MPI_Send(m_filtrada[i], ncol, MPI_UNSIGNED_CHAR, 0, 20, MPI_COMM_WORLD);
        }

    }
    
    for(int i = 0 ; i < filas_local ; i++){
        free(m_local[i]);
    }
    free(m_local);

    for(int i = 0 ; i < filas ; i++){
        free(m_filtrada[i]);
    }
    free(m_filtrada);

    if(myrank == 0){

        for(int i = 0 ; i < nfilas ; i++) free(m_r[i]);
        for(int i = 0 ; i < nfilas+2 ; i++) free(m[i]);
        free(m_r);
        free(m);
    }

    MPI_Finalize();
    return 0;

}
