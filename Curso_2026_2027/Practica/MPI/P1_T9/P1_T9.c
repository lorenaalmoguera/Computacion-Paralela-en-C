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
    int N,r;
    double w;
    double * v = NULL;
    char * filename;

    MPI_Init(&argc, &argv);


    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    MPI_Status status;


    if(myrank == 0){
        w = atof(argv[1]);
        r = atoi(argv[2]);
        N = atoi(argv[3]);
        filename = argv[4];

        v = (double*)malloc(N*sizeof(double));

        FILE * f = fopen(filename, "rb");
        for(int i = 0 ; i < N ; i++) fread(v + i, sizeof(double), 1, f);
        fclose(f);

    }
    MPI_Bcast(&w, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(&r, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);


    int elementos_base = N / nproces;
    int resto = N % nproces;
    int elementos = elementos_base;
    if(myrank == 2) elementos += resto;

    double * vp = (double*)malloc(elementos*sizeof(double));

    int * displ = (int*)malloc(nproces*sizeof(int));
    int * sendcount = (int*)malloc(nproces*sizeof(int));

    if(myrank == 0){

        for(int proceso = 1 ; proceso < nproces ; proceso ++){
            sendcount[proceso] = elementos_base;
            if(proceso == 2) sendcount[proceso] += resto;
        }

        sendcount[0] = elementos;
        displ[0] = 0;

        for(int proceso = 1 ; proceso < nproces ; proceso++){
            displ[proceso] = sendcount[proceso-1] + displ[proceso-1];
        }

        for(int i = 0 ; i < elementos ; i++){
            vp[i] = v[i];
        }

        int inicio = elementos;

        for(int destino = 1 ; destino < nproces ; destino++){
            int cantidad = elementos_base;
            if(destino == 2) cantidad += resto;
            
            MPI_Send(v + inicio, cantidad, MPI_DOUBLE, destino, 10, MPI_COMM_WORLD);

            inicio += cantidad;
        }
    }else{
        MPI_Recv(vp, elementos, MPI_DOUBLE, 0, 10, MPI_COMM_WORLD, &status);
    }

    MPI_Bcast(sendcount, nproces, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(displ, nproces, MPI_INT, 0, MPI_COMM_WORLD);


    for(int k = 0 ; k < r ; k++){
        double suma_local = 0.0;
        for(int i = 0 ; i < elementos ; i++){
            suma_local += vp[i];
        }

        double suma_global;
        MPI_Allreduce(&suma_local, &suma_global, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        double media = suma_global / N;

        for(int i = 0 ; i < elementos ; i++){
            double anterior = vp[i];
            vp[i] = (1.0 - w) * anterior + w * (media - anterior);
        }
    }


    MPI_Gatherv(vp, sendcount[myrank], MPI_DOUBLE, v, sendcount, displ, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if(myrank == 0){
        for(int i = 0 ; i < N ; i++){
            printf("v[%d] = %.2f \n", i, v[i]);
        }

        FILE *f2 = fopen("resultado.bin", "wb");

        for(int i = 0 ; i < N ; i++) fwrite(v+i, sizeof(double), 1, f2);
        fclose(f2);
    }

    free(v);
    free(vp);
    free(sendcount);
    free(displ);

    MPI_Finalize();
    return 0;
}

