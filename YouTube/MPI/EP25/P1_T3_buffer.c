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
    int *buffer = NULL;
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

        buffer = (int*)malloc(ncol*nfilas*sizeof(int));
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


        for(int i = 0 ; i < nfilas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                buffer[i*ncol + j] = M[i][j];
            }
            free(M[i]);
        }
        free(M);
    }

    MPI_Bcast(&nfilas, 1 , MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1 , MPI_INT, 0, MPI_COMM_WORLD);

    int filasbase = nfilas / nproces;
    int resto = nfilas % nproces;
    int filaslocales = filasbase;
    if(myrank == rangoresto) filaslocales += resto;
    int enterosLocales = filaslocales * ncol;


    int * desp_cnt = (int*)malloc(nproces*sizeof(int));; // cantidad de enteros a mandar
    int * send_cnt = (int*)malloc(nproces*sizeof(int)); // desplazamiento de enteros a mandar
    int * cantidadMedias = (int*)malloc(nproces*sizeof(int));
    int * desplazamientosMedias = (int*)malloc(nproces*sizeof(int));

    int * buffer_local = (int*)malloc(enterosLocales*sizeof(int));
    mediasLocales = (double*)malloc(filaslocales*sizeof(double));

    if(myrank == 0){

        int inicio = 0;
        for(int p = 0 ; p < nproces ; p++){
            int filas = filasbase;
            if(p == rangoresto){
                filas += resto;
            }


            send_cnt[p] = filas * ncol;
            desp_cnt[p] = inicio * ncol;
            cantidadMedias[p] = filas;
            desplazamientosMedias[p] = inicio;
            inicio += filas;
        }

    }

    MPI_Scatterv(buffer, send_cnt, desp_cnt, MPI_INT, buffer_local, enterosLocales, MPI_INT, 0, MPI_COMM_WORLD);

    for(int i = 0 ; i < filaslocales ; i++){

        double suma = 0.0;

        for(int j = 0 ; j < ncol ; j++){
            suma += buffer_local[i * ncol + j];
        }
        mediasLocales[i] = suma/ncol;

    }

    MPI_Gatherv(mediasLocales, filaslocales, MPI_DOUBLE, resultado, cantidadMedias, desplazamientosMedias, MPI_DOUBLE, 0, MPI_COMM_WORLD);


    if(myrank == 0){
        FILE *f = fopen("resultado.bin", "wb");
        fwrite(resultado, sizeof(double), nfilas, f);
        fclose(f);
    }




    free(desp_cnt); // cantidad de enteros a mandar
    free(send_cnt); // desplazamiento de enteros a mandar
    free(cantidadMedias);
    free(desplazamientosMedias);
    free(buffer_local);


    free(mediasLocales);

    if(myrank == 0){
        free(resultado);
        free(buffer);   
    }

    MPI_Finalize();
    return 0;
}
