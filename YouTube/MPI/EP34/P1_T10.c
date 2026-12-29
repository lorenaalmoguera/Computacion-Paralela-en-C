#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>

int main(int argc, char* argv[]){

    int myrank, nproces;
    int n, r;
    char *filename;

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);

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

        x = (float*)malloc(n*sizeof(float));

        FILE * f = fopen(filename, "rb");
        for(int i = 0 ; i <= n ; i++){
            if(i == 0){
                fread(x, sizeof(float), n, f);
            }else{
                fread(mat[i-1], sizeof(float), n, f);
            }
        }
        fclose(f);
    }

    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&r, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if(myrank != 0){
        x = (float*)malloc(n*sizeof(float));
    }

    MPI_Bcast(x, n, MPI_FLOAT, 0, MPI_COMM_WORLD);

    int elem_procesar = n / nproces;
    int resto = n % nproces;
    int elem = elem_procesar;
    if(myrank == 0) elem += resto;

    float **mat_p = (float**)malloc(elem*sizeof(float*));
    for(int i = 0 ; i < elem ; i++){
        mat_p[i] = (float*)malloc(n*sizeof(float));
    }

    float *xp = (float*)malloc(elem*sizeof(float));

    if(myrank == 0){
        for(int i = 0 ; i < elem ; i++){
            for(int j = 0 ; j < n ; j++){
                mat_p[i][j] = mat[i][j];
            }
        }

        int inicio = elem;

        for(int destino = 1 ; destino < nproces ; destino++){

            int cantidad = elem_procesar;
            for(int i = 0 ; i < cantidad; i++){
                MPI_Send(mat[inicio+i], n, MPI_FLOAT, destino, 10, MPI_COMM_WORLD);
            }
            inicio += cantidad;
        }
    }else{
        for(int i = 0 ; i < elem ; i++){
            MPI_Recv(mat_p[i], n, MPI_FLOAT, 0, 10, MPI_COMM_WORLD, &status);
        }
    }

    int *sendcount = (int*)malloc(nproces*sizeof(int));
    int *displ = (int*)malloc(nproces*sizeof(int));


    sendcount[0] = elem_procesar + resto;
    displ[0] = 0;
    for(int proceso = 1 ; proceso < nproces; proceso++){
        sendcount[proceso] = elem_procesar;
        displ[proceso] = sendcount[proceso-1] + displ[proceso-1];
    }

    FILE *fmax = NULL;
    if(myrank == 0){
        fmax = fopen("maximos.txt", "w");
    }

    int inicio = displ[myrank];
    for(int k = 0 ; k < r ; k++){
        for(int i = 0 ; i < elem ; i++){
            float suma = 0;
            for(int j = 0 ; j < n ; j++){
                suma += mat_p[i][j]*x[j];
            }
            xp[i] = suma;
        }

        float maximo_local = 0;
        for(int i = 0 ; i < elem ; i++){
            float absoluto = x[inicio + i];
            if(absoluto < 0){
                absoluto = -absoluto;
            }
            if(absoluto > maximo_local){
                maximo_local = absoluto;
            }
        }
        float maximo;
        MPI_Allreduce(&maximo_local, &maximo, 1, MPI_FLOAT, MPI_MAX, MPI_COMM_WORLD);

        if(myrank == 0){
            fprintf(fmax, "%.9g\n", maximo);
        }

        for(int i = 0 ; i < elem ; i++){
            xp[i] = xp[i] / maximo;
        }

        MPI_Allgatherv(xp, elem, MPI_FLOAT, x, sendcount, displ, MPI_FLOAT, MPI_COMM_WORLD);
    }

    if(myrank == 0){
        fclose(fmax);
        FILE * fvector = fopen("vector_final.bin", "wb");
        fwrite(x, sizeof(float), n, fvector);
        fclose(fvector);
        
        for(int i = 0 ; i < n ; i++){
            free(mat[i]);
        }
        free(mat);
    }

    free(mat_p);
    free(xp);
    free(x);
    free(sendcount);
    free(displ);

    MPI_Finalize();
    return 0;
}