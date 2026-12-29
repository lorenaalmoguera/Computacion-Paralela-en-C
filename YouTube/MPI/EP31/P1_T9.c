/*
# Práctica MPI 1

## T9 - Prueba de evaluación

Se debe desarrollar un código paralelo usando MPI que implemente un algoritmo iterativo de transformación de un vector de números reales, todos de tipo `double`.

Se considera un vector $x^{(k)}$ de tamaño $N$, donde $k$ representa la iteración actual. Para $k = 0, \ldots, r - 1$, se aplicará el siguiente esquema:

$$
x_i^{(k+1)} = (1 - \omega)x_i^{(k)} + \omega\left(\mu^{(k)} - x_i^{(k)}\right)
$$

La magnitud $\mu^{(k)}$ representa la media aritmética de todos los elementos del vector en la iteración $k$:

$$
\mu^{(k)} = \frac{1}{N}\sum_i x_i^{(k)}
$$

- $x_i$ son vectores de tamaño $N$.
- $\omega$ y $\mu$ son escalares de tipo `double`.

### Parámetros de entrada

- $N$: tamaño del vector, entero estrictamente mayor que cero.
- $r$: número de iteraciones, entero mayor o igual que cero.
- $\omega$: parámetro de tipo `double`, estrictamente mayor que $0$ y menor que $1$.

El vector inicial $x^{(0)}$ está almacenado en el fichero binario `vector.bin`.

### Requisitos

- Distribución inicial del vector con comunicaciones punto a punto.
- Resto del procesamiento sin restricciones.
- No se realiza control de errores.

*/


#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

int main(int argc, char* argv[]){

    int nproces, myrank;
    char * filename;

    int N, r;
    double w;

    double * x = NULL;

    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    MPI_Status status;

    if(myrank == 0){
        N = atoi(argv[1]);
        r = atoi(argv[2]);
        w = atof(argv[3]);
        filename = argv[4];

        x = (double*)malloc(N*sizeof(double));

        FILE *f = fopen(filename, "rb");
        for(int i = 0 ; i < N ; i++){
            fread(x+i, sizeof(double), 1, f);
        }

        fclose(f);
    }


    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&r, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&w, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);


    if(!(w > 0.0 && w < 1.0)){
        if(myrank == 0){
            printf("w debe ser mayor que 0 y menor que 1.\n");
        }
        free(x);
        MPI_Finalize();
        return -1;
    }


    int elementos_base = N / nproces;
    int resto = N % nproces;
    int elementos = elementos_base;
    if(myrank == 2) elementos += resto;

    double * xp = (double*)malloc(elementos*sizeof(double));

    int * displ = (int*)malloc(nproces*sizeof(int));
    int * sendcounts = (int*)malloc(nproces*sizeof(int));

    if(myrank == 0){

        sendcounts[0] = elementos;
        displ[0] = 0;

        for(int proceso = 1 ; proceso < nproces ; proceso++){
            sendcounts[proceso] = elementos_base;
            if(proceso == 2) sendcounts[proceso] += resto;
        
            displ[proceso] = sendcounts[proceso-1] + displ[proceso-1];
        }


        for(int i = 0 ; i < elementos ; i++){
            xp[i] = x[i];
        }

        int inicio = elementos;

        for(int destino = 1 ; destino < nproces ; destino++){
            int cantidad = elementos_base;
            if(destino == 2) cantidad += resto;
            
            MPI_Send(x + inicio, cantidad, MPI_DOUBLE, destino, 10, MPI_COMM_WORLD);
            inicio += cantidad;
        }
    }else{
        MPI_Recv(xp,elementos, MPI_DOUBLE, 0, 10, MPI_COMM_WORLD, &status);
    }


    MPI_Bcast(sendcounts, nproces, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(displ, nproces, MPI_INT, 0, MPI_COMM_WORLD);


    for(int k = 0 ; k < r ; k++){
        //printf("proceso: %d en %d iteración\n", myrank, k);
        double suma_local = 0.0;
        for(int i = 0 ; i < elementos ; i++) suma_local += xp[i];

        double suma_global;
        MPI_Allreduce(&suma_local, &suma_global, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        double media = suma_global / N;

        for(int i = 0 ; i < elementos ; i++){
            double anterior = xp[i];
            xp[i] = (1.0-w)*anterior + w * ( media - anterior );
        }
    }

    MPI_Gatherv(xp, sendcounts[myrank], MPI_DOUBLE, x, sendcounts, displ, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if(myrank == 0){
        for(int i = 0 ; i < N ; i++){
            printf("x[%d] = %.2f \n", i, x[i]);
        }

        FILE *f2 = fopen("resultado.bin", "wb");
        for(int i = 0 ; i < N ; i++) fwrite(x+i, sizeof(double), 1, f2);
        fclose(f2);
    
    }

    free(x);
    free(xp);
    free(sendcounts);
    free(displ);

    MPI_Finalize();

    return 0;
}

