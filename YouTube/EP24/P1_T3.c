/*
# Tarea 3

Se debe desarrollar un código paralelo usando **MPI** que procese una matriz de tamaño **n filas × m columnas**, con ambos valores pasados por parámetro.

La matriz la genera el **proceso 0**, considerando que se referencia con un **puntero doble** y, por tanto, no están todos los datos contiguos en memoria. Los datos son de tipo **entero**.

El resultado es un **vector que almacena la media de todas y cada una de las filas**. El **proceso 0** debe guardar dicho vector en un **fichero binario**.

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

    int filasbase = nfilas / nproces;
    int resto = nfilas % nproces;
    int filaslocales = filasbase;
    if(myrank == rangoresto) filaslocales += resto;

    mediasLocales = (double*)malloc(filaslocales*sizeof(double));
    matrizLocal = (int**)malloc(filaslocales*sizeof(int*));
    for(int i = 0 ; i < filaslocales ; i++){
        matrizLocal[i] = (int*)malloc(ncol*sizeof(int));
    }

    if(myrank == 0){

        int inicio = filaslocales;
        for(int destino = 1 ; destino < nproces ; destino++){
            int cantidad = filasbase;
            if(destino == rangoresto) cantidad += resto;
            
            for(int i = 0 ; i < cantidad ; i++){
                MPI_Send(M[inicio+i],ncol, MPI_INT, destino, 10, MPI_COMM_WORLD);
            }
            inicio += cantidad;
        }

        for(int i = 0 ; i < filaslocales ; i++){
            for(int j = 0 ; j < ncol ; j++){
                matrizLocal[i][j] = M[i][j];
            }
        }
        
    }else{
        for(int i = 0 ; i < filaslocales ; i++){
            MPI_Recv(matrizLocal[i], ncol, MPI_INT, 0, 10, MPI_COMM_WORLD, &status);
        }
    }


    for(int i = 0 ; i < filaslocales ; i++){

        double suma = 0.0;

        for(int j = 0 ; j < ncol ; j++){
            suma += matrizLocal[i][j];
        }
        mediasLocales[i] = suma/ncol;

    }

    if(myrank == 0){
        int inicio = filaslocales;

        for(int i = 0 ; i < filaslocales ; i++){
            resultado[i] = mediasLocales[i];
        }

        for(int origen = 1 ; origen < nproces ; origen++){
            int cantidad = filasbase;
            if(origen == rangoresto) cantidad += resto;

            MPI_Recv(resultado + inicio, cantidad, MPI_DOUBLE, origen, 11, MPI_COMM_WORLD, &status);
            inicio += cantidad;
        }
    }else{
        MPI_Send(mediasLocales, filaslocales, MPI_DOUBLE, 0, 11, MPI_COMM_WORLD);
    }




    if(myrank == 0){
        FILE *f = fopen("resultado.bin", "wb");
        fwrite(resultado, sizeof(double), nfilas, f);
        fclose(f);
    }




    free(mediasLocales);
    for(int i = 0 ; i < filaslocales ; i++){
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
