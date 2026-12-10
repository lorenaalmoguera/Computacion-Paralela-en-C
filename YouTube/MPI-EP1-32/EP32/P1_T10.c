/*
# Práctica MPI 1

## Tarea 10

Desarrollar un programa paralelo para arquitecturas de memoria distribuida utilizando MPI y lenguaje C (no C++) que implemente el siguiente esquema iterativo para $k = 0, \ldots, r - 1$:

$$
x^{(k+1)} = \frac{M x^{(k)}}{\max\left(\left|x^{(k)}\right|\right)}
$$

- $M$ es una matriz cuadrada de $n \times n$.
- $x^{(l)}$ son vectores de tamaño $n$.
- $\max\left(\left|x^{(k)}\right|\right)$ es el mayor valor absoluto de los elementos de $x^{(k)}$.

### Parámetros de entrada

- $n$: tamaño del vector, entero estrictamente mayor que cero.
- $r$: número de iteraciones, entero mayor o igual que cero.

Todos los datos son de tipo `float`.

El vector inicial $x^{(0)}$ y la matriz $M$ están almacenados en el fichero binario `datos.bin`. Primero se almacena el vector y después la matriz por filas.

### Requisitos

- No se realiza control de errores.

### Salida

El proceso 0 guarda en un fichero binario el último vector y en un fichero de texto todos los máximos.


*/

#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>

int main(int argc, char* argv[]){

    int myrank, nproces;
    int n, r;
    char* filename;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);

    MPI_Status status;

    float **mat = NULL;
    float *x = NULL;

    if(myrank == 0){
        n = atoi(argv[1]);
        r = atoi(argv[2]);
        filename = "datos.bin";

        mat = (float**)malloc(n*sizeof(float*));
        for(int i = 0 ; i < n ; i++){
            mat[i] = (float*)malloc(n*sizeof(float));
        }

        x = (float*)malloc(n * sizeof(float));

        FILE *f = fopen(filename, "rb");
        for(int i = 0 ; i <= n; i++){
            if(i == 0){
                fread(x, sizeof(float), n, f);
            }else{
                fread(mat[i - 1], sizeof(float), n, f);
            }
        }
        fclose(f);

    }

    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&r, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if(myrank != 0){
        x = (float*)malloc(n * sizeof(float));
    }
    MPI_Bcast(x, n, MPI_FLOAT, 0, MPI_COMM_WORLD);

    int elem_procesar = n / nproces;
    int resto = n % nproces;
    int elem = elem_procesar;
    if(myrank == 0) elem += resto;

    float ** mat_p = (float**)malloc(elem*sizeof(float*));
    for(int i = 0 ; i < elem ; i++){
        mat_p[i] = (float*)malloc(n*sizeof(float));
    }

    float * xp = (float*)malloc(elem*sizeof(float));

    if(myrank == 0){

        for(int i = 0 ; i < elem ; i++){
            for(int j = 0 ; j < n ; j++){
                mat_p[i][j] = mat[i][j];
            }
        }

        int inicio = elem;

        for(int destino = 1 ; destino < nproces ; destino++){

            int cantidad = elem_procesar;

            for(int i = 0 ; i < cantidad ; i++){
                MPI_Send(mat[inicio + i], n, MPI_FLOAT, destino, 10, MPI_COMM_WORLD);

            }

            inicio += cantidad;
        }
    }else{
        for(int i = 0 ; i < elem ; i++){
            MPI_Recv(mat_p[i], n, MPI_FLOAT, 0, 10, MPI_COMM_WORLD, &status);
        }
    }

    int *sendcount = (int*)malloc(nproces * sizeof(int));
    int *displ = (int*)malloc(nproces * sizeof(int));

    sendcount[0] = elem_procesar + resto;
    displ[0] = 0;
    for(int proceso = 1; proceso < nproces; proceso++){
        sendcount[proceso] = elem_procesar;
        displ[proceso] = displ[proceso - 1] + sendcount[proceso - 1];
    }

    FILE *fmax = NULL;
    if(myrank == 0){
        fmax = fopen("maximos.txt", "w");
    }

    int inicio = displ[myrank];
    for(int k = 0; k < r; k++){
        for(int i = 0; i < elem; i++){
            float suma = 0.0f;
            for(int j = 0; j < n; j++){
                suma += mat_p[i][j] * x[j];
            }
            xp[i] = suma;
        }

        /* El máximo se calcula sobre el vector actual. */
        float maximo_local = 0.0f;
        for(int i = 0; i < elem; i++){
            float absoluto = x[inicio + i];
            if(absoluto < 0.0f){
                absoluto = -absoluto;
            }
            if(absoluto > maximo_local){
                maximo_local = absoluto;
            }
        }

        float maximo;
        MPI_Allreduce(&maximo_local, &maximo, 1, MPI_FLOAT, MPI_MAX,
                      MPI_COMM_WORLD);

        if(myrank == 0){
            fprintf(fmax, "%.9g\n", maximo);
        }

        for(int i = 0; i < elem; i++){
            xp[i] = xp[i] / maximo;
        }

        /* Todos reciben el vector completo para la siguiente vuelta. */
        MPI_Allgatherv(xp, elem, MPI_FLOAT, x, sendcount, displ, MPI_FLOAT,
                       MPI_COMM_WORLD);
    }

    if(myrank == 0){
        fclose(fmax);

        FILE *fvector = fopen("vector_final.bin", "wb");
        fwrite(x, sizeof(float), n, fvector);
        fclose(fvector);

        for(int i = 0; i < n; i++){
            free(mat[i]);
        }
        free(mat);
    }

    for(int i = 0; i < elem; i++){
        free(mat_p[i]);
    }
    free(mat_p);
    free(xp);
    free(x);
    free(sendcount);
    free(displ);

    MPI_Finalize();
    return 0;
}
