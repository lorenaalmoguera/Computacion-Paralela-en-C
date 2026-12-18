/*
# Tarea 4

Se debe desarrollar un programa paralelo usando **MPI** que procese una matriz de **n filas × m columnas**. Ambas dimensiones se pasan por parámetro.

El **proceso 0** genera la matriz. Los datos son de tipo **entero** y la matriz se referencia con un **puntero doble**, por lo que las filas no se almacenan necesariamente de forma contigua en memoria.

El resultado es un **vector con la media de cada columna**. El **proceso 0** guarda el vector en un **fichero binario**.

*/


#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <time.h>

int main(int argc, char *argv[]) {
    int myrank, nproces;
    int **M = NULL;
    int **matrizLocal = NULL;
    double *resultado = NULL;
    double *mediasLocales = NULL;

    
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    MPI_Status status;
    // rango resto -> si hay > 3 procesos será el proceso 3, sino es el caso, es el 0.

    int rangoresto;
    int nfilas, ncol;
    
    if(nproces > 3){
        rangoresto = 3;
    }else{
        rangoresto = 0;
    }

    if(myrank == 0){
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);

        resultado = (double*)malloc(nfilas*sizeof(double));
        M = (int**)malloc(nfilas*sizeof(int*));
        for(int i = 0 ; i < nfilas ; i++){
            M[i] = (int*)malloc(ncol*sizeof(int));
        }


        srand((unsigned)time(NULL));
        for(int i = 0 ; i < nfilas ; i++){
            for(int j = 0 ; j < ncol ; j++){

                M[i][j] = rand() % 100001;

            }
        }

    }

    MPI_Bcast(&nfilas, 1 , MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1 , MPI_INT, 0, MPI_COMM_WORLD);

    int columnasbase = ncol / nproces;
    int resto = ncol % nproces;
    int columnaslocales = columnasbase;
    if(myrank == rangoresto) columnaslocales += resto;

    mediasLocales = (double*)malloc(columnaslocales*sizeof(double));
    matrizLocal = (int**)malloc(nfilas*sizeof(int*));
    for(int i = 0 ; i < nfilas ; i++){
        matrizLocal[i] = (int*)malloc(columnaslocales*sizeof(int));
    }

    if(myrank == 0){

        int inicio = columnaslocales;
        for(int destino = 1 ; destino < nproces ; destino++){
            int cantidad = columnasbase;
            if(destino == rangoresto) cantidad += resto;
            
            for(int i = 0 ; i < nfilas ; i++){
                MPI_Send(M[inicio+i], cantidad, MPI_INT, destino, 10, MPI_COMM_WORLD);
            }
            inicio += cantidad;
        }

        for(int i = 0 ; i < nfilas ; i++){
            for(int j = 0 ; j < columnaslocales ; j++){
                matrizLocal[i][j] = M[i][j];
            }
        }
        
    }else{
        for(int i = 0 ; i < nfilas ; i++){
            MPI_Recv(matrizLocal[i], columnaslocales, MPI_INT, 0, 10, MPI_COMM_WORLD, &status);
        }
    }


    for(int j = 0 ; j < columnaslocales ; j++){

        double suma = 0.0;

        for(int i = 0 ; i < nfilas ; i++){
            suma += matrizLocal[i][j];
        }
        mediasLocales[j] = suma / nfilas;

     

    }

    if(myrank == 0){
        int inicio = columnaslocales;

        for(int i = 0 ; i < columnaslocales ; i++){
            resultado[i] = mediasLocales[i];
        }


        for(int origen = 1 ; origen < nproces ; origen++){
            int cantidad = columnasbase;
            if(origen == rangoresto) cantidad += resto;

            MPI_Recv(resultado + inicio, cantidad, MPI_DOUBLE, origen, 11, MPI_COMM_WORLD, &status);
            inicio += cantidad;
        }
    }else{
        MPI_Send(mediasLocales, columnaslocales, MPI_DOUBLE, 0, 11, MPI_COMM_WORLD);
    }




    if(myrank == 0){
        FILE *f = fopen("resultado.bin", "wb");
        fwrite(resultado, sizeof(double), ncol, f);
        fclose(f);
    }




    free(mediasLocales);
    for(int i = 0 ; i < nfilas ; i++){
        free(matrizLocal[i]);
    }


    free(matrizLocal);

    if(myrank == 0){
        free(resultado);
        for(int i = 0 ; i < nfilas ; i++){
            free(M[i]);
        }
        free(M);
    }


    MPI_Finalize();
    return 0;
}
