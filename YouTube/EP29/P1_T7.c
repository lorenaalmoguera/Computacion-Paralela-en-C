/*
# Tarea 6

Se debe desarrollar un programa paralelo usando **MPI** que procese una imagen de **n filas × m columnas**. Cada píxel es un `unsigned char` de **8 bits**.

La imagen de entrada está almacenada en **formato RAW por filas**. El **proceso 0** debe guardar la imagen filtrada en el mismo formato.

Se aplica un **filtro gaussiano horizontal de 1 × 5** con pesos `[1, 4, 6, 4, 1]`. Se filtran **todos los píxeles** aplicando una **extensión simétrica**.

La extensión simétrica se realiza en memoria de dos formas:

1. El **proceso 0** extiende toda la imagen y después la distribuye.
2. **Cada proceso** realiza la extensión sobre el bloque de filas que procesa.

Las imágenes se pueden visualizar en [Photopea](https://www.photopea.com/).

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

    // Comprobar los argumentos antes de acceder a argv.
    if(argc != 5){
        if(myrank == 0){
            fprintf(stderr, "Uso: %s filas columnas archivo.raw rango_resto\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }
    
    MPI_Status status;

    unsigned char ** m = NULL;
    unsigned char ** m_local = NULL;

    if(myrank == 0){
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
        filename = argv[3];
        rango_resto = atoi(argv[4]);


        m = (unsigned char**)malloc(nfilas*sizeof(unsigned char*));
        for(int i = 0 ; i < nfilas ; i++){
            m[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));
        }

        FILE * f = fopen(filename, "rb");
        for(int i = 0 ; i < nfilas ; i++){
            fread(m[i], sizeof(unsigned char), ncol, f);
        }
        fclose(f);

    }

    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&rango_resto, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if(ncol < 3){
        if(myrank == 0){
            for(int i = 0 ; i < nfilas ; i++) free(m[i]);
            free(m);
        }

        MPI_Finalize();
        return -1;
    } 



    int filasbase = nfilas / nproces;
    int filas = filasbase;
    int resto = nfilas % nproces;

    if(myrank == rango_resto) filas += resto;

    int primera_local = 0;
    int filas_local = filas;

    /* Solo añadir filas vecinas si hay varios bloques con datos. */
    if(nproces > 1 && filasbase > 0){
        if(myrank == 0){
            filas_local += 1;
        }else if(myrank == nproces - 1){
            primera_local = 1;
            filas_local += 1;
        }else{
            primera_local = 1;
            filas_local += 2;
        }
    }

    m_local = (unsigned char**)malloc(filas_local*sizeof(unsigned char*));
    for(int i = 0 ; i < filas_local ; i++) m_local[i] = (unsigned char*)malloc((ncol)*sizeof(unsigned char));


    if(myrank == 0){

        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m_local[primera_local+i][j] = m[i][j];
            }
        }

        if(nproces > 1 && filasbase > 0){
            for(int j = 0; j < ncol; j++){
                m_local[primera_local + filas][j] = m[filas][j];
            }
        }

        int inicio = filas;
        int cantidad;


        for(int i = 1 ; i < nproces ; i++){
            if(i == rango_resto){
                cantidad = filasbase + resto;
            }else{
                cantidad = filasbase;
            }
            for(int j = 0 ; j < cantidad ; j++){
                MPI_Send(m[inicio + j], ncol, MPI_UNSIGNED_CHAR, i, 10, MPI_COMM_WORLD);
            }

            if(filasbase>0){
                MPI_Send(m[inicio-1], ncol, MPI_UNSIGNED_CHAR, i, 16, MPI_COMM_WORLD);
            }
            

            if(i < nproces-1 && filasbase>0) MPI_Send(m[inicio+cantidad], ncol, MPI_UNSIGNED_CHAR, i, 15, MPI_COMM_WORLD);
            inicio += cantidad;
        }

    }else{
        // filas propias
        for(int i = 0 ; i < filas ; i++){
            MPI_Recv(m_local[primera_local+i], ncol, MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, &status);
        }

        // si el reparto tiene varias filas de bloque, recibir el de arriba
        if(filasbase > 0){
            MPI_Recv(m_local[0], ncol, MPI_UNSIGNED_CHAR, 0, 16, MPI_COMM_WORLD, &status);
        }

        // si ademas no soy el ultimo rango, recibir la de abajo
        if(filasbase > 0 && myrank < nproces-1) MPI_Recv(m_local[primera_local+filas], ncol, MPI_UNSIGNED_CHAR, 0, 15, MPI_COMM_WORLD, &status);
    }


    unsigned char ** m_filtrada =(unsigned char**)malloc(filas*sizeof(unsigned char*));
    for(int i = 0 ; i < filas ; i++) m_filtrada[i] = (unsigned char*)malloc(ncol*sizeof(unsigned char));

    for(int i = primera_local ; i < primera_local+filas ; i++){
        int fila_resultado = i-primera_local;

        for(int j = 0; j < ncol; j++){
            if(i == 0 || i == filas_local-1 || j == 0 || j == ncol-1){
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

        for(int i = 1 ; i < nproces ; i++){
            int cantidad = filasbase;
            if(i == rango_resto) cantidad += resto;

            for(int j = 0 ; j < cantidad ; j++){
                MPI_Recv(m[inicio+j], ncol, MPI_UNSIGNED_CHAR, i, 11, MPI_COMM_WORLD, &status);
            }

            inicio += cantidad;

        }

        FILE * f2 = fopen("resultado.raw", "wb");
        for(int i = 0 ; i < nfilas ;  i++) fwrite(m[i], sizeof(unsigned char), ncol, f2);
        fclose(f2);

    }else{
        for(int i = 0 ; i < filas; i++){
            MPI_Send(m_filtrada[i], ncol, MPI_UNSIGNED_CHAR, 0, 11, MPI_COMM_WORLD);
        }
    }

    if(myrank == 0){
        for(int i = 0 ; i < nfilas ; i++) free(m[i]);
        free(m);
    }


    for(int i = 0 ; i < filas ; i++) free(m_local[i]);
    free(m_local);

    for(int i = 0 ; i < filas ; i++) free(m_filtrada[i]);
    free(m_filtrada);

    MPI_Finalize();
    return 0;
}