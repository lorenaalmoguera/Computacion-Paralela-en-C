#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

int main(int argc, char *argv[]) {
    int rango, nproces;
    int nfilas, ncol;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    if (rango == 0) {
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
    }

    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int rangoResto = 0;
    if (nproces > 3) {
        rangoResto = 3;
    }
    int filasBase = nfilas / nproces;
    int resto = nfilas % nproces;
    int filasLocales = filasBase;
    if (rango == rangoResto) {
        filasLocales += resto;
    }
    int enterosLocales = filasLocales * ncol;

    int *buffer = NULL;
    double *resultado = NULL;
    int *cantidadesEnteros = NULL;
    int *desplazamientosEnteros = NULL;
    int *cantidadesMedias = NULL;
    int *desplazamientosMedias = NULL;
    int reservaEnteros = enterosLocales;
    int reservaMedias = filasLocales;
    if (filasLocales == 0) {
        // Los rangos sin filas participan en ambas colectivas con count = 0.
        reservaEnteros = 1;
        reservaMedias = 1;
    }
    int *bufferLocal = (int*)malloc(reservaEnteros * sizeof(int));
    double *mediasLocales = (double*)malloc(reservaMedias * sizeof(double));

    if (rango == 0) {
        int **matriz = (int**)malloc(nfilas * sizeof(int*));
        buffer = (int*)malloc(nfilas * ncol * sizeof(int));
        resultado = (double*)malloc(nfilas * sizeof(double));
        cantidadesEnteros = (int*)malloc(nproces * sizeof(int));
        desplazamientosEnteros = (int*)malloc(nproces * sizeof(int));
        cantidadesMedias = (int*)malloc(nproces * sizeof(int));
        desplazamientosMedias = (int*)malloc(nproces * sizeof(int));

        srand((unsigned)time(NULL));
        for (int i = 0; i < nfilas; i++) {
            matriz[i] = (int*)malloc(ncol * sizeof(int));
            for (int j = 0; j < ncol; j++) {
                matriz[i][j] = rand() % 100001;
            }
        }

        // Las filas reservadas por separado se copian en orden al buffer.
        for (int i = 0; i < nfilas; i++) {
            for (int j = 0; j < ncol; j++) {
                buffer[i * ncol + j] = matriz[i][j];
            }
            free(matriz[i]);
        }
        free(matriz);

        int primeraFila = 0;
        for (int p = 0; p < nproces; p++) {
            int filas = filasBase;
            if (p == rangoResto) {
                filas += resto;
            }
            // Scatterv cuenta enteros. Gatherv cuenta una media por fila.
            cantidadesEnteros[p] = filas * ncol;
            desplazamientosEnteros[p] = primeraFila * ncol;
            cantidadesMedias[p] = filas;
            desplazamientosMedias[p] = primeraFila;
            primeraFila += filas;
        }
    }

    MPI_Scatterv(buffer, cantidadesEnteros, desplazamientosEnteros, MPI_INT,
                 bufferLocal, enterosLocales, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < filasLocales; i++) {
        double suma = 0.0;
        for (int j = 0; j < ncol; j++) {
            suma += bufferLocal[i * ncol + j];
        }
        mediasLocales[i] = suma / ncol;
    }

    MPI_Gatherv(mediasLocales, filasLocales, MPI_DOUBLE,
                resultado, cantidadesMedias, desplazamientosMedias, MPI_DOUBLE,
                0, MPI_COMM_WORLD);

    if (rango == 0) {
        FILE *fichero = fopen("resultado.bin", "wb");
        fwrite(resultado, sizeof(double), nfilas, fichero);
        fclose(fichero);
    }

    free(buffer);
    free(bufferLocal);
    free(resultado);
    free(mediasLocales);
    free(cantidadesEnteros);
    free(desplazamientosEnteros);
    free(cantidadesMedias);
    free(desplazamientosMedias);

    MPI_Finalize();
    return 0;
}
