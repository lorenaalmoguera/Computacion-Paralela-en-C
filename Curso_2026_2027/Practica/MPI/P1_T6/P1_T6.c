/*
Se debe desarrollar un programa paralelo usando **MPI** que procese una imagen de **n filas × m columnas**. Cada píxel es un `unsigned char` de **8 bits**.

La imagen de entrada está almacenada en **formato RAW por filas**. El **proceso 0** debe guardar la imagen filtrada en el mismo formato.

Se aplica un **filtro gaussiano horizontal de 1 × 5** con pesos `[1, 4, 6, 4, 1]`. Se filtran todos los píxeles mediante extensión simétrica. Cada proceso extiende las filas de su bloque después del reparto (versión B).

Las imágenes se pueden visualizar en [Photopea](https://www.photopea.com/).
*/

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

int main(int argc, char* argv[]){

    int nproces, myrank;
    int nfilas, ncol;
    char *filename;

    // Iniciar MPI y obtener el rango y el número de procesos.
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nproces);
    
    MPI_Status status;

    unsigned char ** m = NULL;
    unsigned char ** m_local = NULL;

    // El proceso 0 lee las dimensiones y el nombre del archivo.
    if(myrank == 0){
        nfilas = atoi(argv[1]);
        ncol = atoi(argv[2]);
        filename = argv[3];
    }

    // Compartir las dimensiones con todos los procesos.
    MPI_Bcast(&nfilas, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&ncol, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // El reflejo necesita al menos tres columnas originales.
    if(ncol < 3){
        MPI_Finalize();
        return 1;
    }

    // Reservar la imagen completa en el proceso 0 y leer el RAW fila a fila.
    if(myrank == 0){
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

    // Calcular las filas de cada proceso. El proceso 0 se queda con el resto.
    int filasbase = nfilas / nproces;
    int filas = filasbase;
    int resto = nfilas % nproces;

    if(myrank == 0) filas += resto;

    // Reservar dos posiciones extra a cada lado de cada fila local.
    m_local = (unsigned char**)malloc(filas*sizeof(unsigned char*));
    for(int i = 0 ; i < filas ; i++) m_local[i] = (unsigned char*)malloc((ncol + 4) * sizeof(unsigned char));

    // Repartir los píxeles originales usando la etiqueta 10.
    if(myrank == 0){
        // Copiar las filas propias del proceso 0 a partir de la posición 2.
        for(int i = 0 ; i < filas ; i++){
            for(int j = 0 ; j < ncol ; j++){
                m_local[i][j + 2] = m[i][j];
            }
        }

        // Enviar a cada proceso las filas de su bloque.
        int inicio = filas;
        for(int i = 1 ; i < nproces ; i++){
            for(int j = 0 ; j < filasbase ; j++){
                MPI_Send(m[inicio + j], ncol, MPI_UNSIGNED_CHAR, i, 10, MPI_COMM_WORLD);
            }
            inicio += filasbase;
        }

    }else{
        
        // Recibir desde la posición 2 para dejar hueco a los reflejos.
        for(int i = 0 ; i < filas ; i++){
            MPI_Recv(&m_local[i][2], ncol, MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, &status);
        }
        
    }

    // Reflejar dos píxeles a cada lado de las filas de este proceso.
    for(int i = 0 ; i < filas ; i++){
        m_local[i][0] = m_local[i][4];
        m_local[i][1] = m_local[i][3];
        m_local[i][ncol + 2] = m_local[i][ncol];
        m_local[i][ncol + 3] = m_local[i][ncol - 1];
    }

    // Filtrar las ncol posiciones originales de cada fila.
    for(int i = 0 ; i < filas ; i++){
        // Conservar los vecinos izquierdos originales al sobrescribir la fila.
        int sum = 0;
        unsigned char izq2 = m_local[i][0];
        unsigned char izq1 = m_local[i][1];
        for(int j = 2 ; j < ncol + 2 ; j++){
            unsigned char centro = m_local[i][j];
            //[1, 4, 6, 4, 1]
            sum = 1 * izq2 + 4 * izq1 + 6*centro + 4 * m_local[i][j+1] + 1 * m_local[i][j+2];
            m_local[i][j] = sum / 16;
            izq2 = izq1;
            izq1 = centro;
        }
    }

    // Reunir los resultados en el proceso 0 usando la etiqueta 11.
    if(myrank == 0){
        // Copiar los resultados propios desde la posición 2.
        for(int i = 0; i < filas; i++){
            for(int j = 0; j < ncol; j++){
                m[i][j] = m_local[i][j + 2];
            }
        }

        // Recibir los bloques filtrados en su posición dentro de la imagen.
        int inicio = filas;

        for(int i = 1 ; i < nproces ; i++){
            for(int j = 0 ; j < filasbase ; j++){
                MPI_Recv(m[inicio+j], ncol, MPI_UNSIGNED_CHAR, i, 11, MPI_COMM_WORLD, &status);
            }
            inicio += filasbase;

        }

        // Guardar los ncol píxeles filtrados de cada fila en el RAW.
        FILE * f2 = fopen("resultado.raw", "wb");
        for(int i = 0 ; i < nfilas ;  i++) fwrite(m[i], sizeof(unsigned char), ncol, f2);
        fclose(f2);

    }else{
        // Enviar los resultados a partir de la posición 2 de cada fila local.
        for(int i = 0 ; i < filas; i++){
            MPI_Send(&m_local[i][2], ncol, MPI_UNSIGNED_CHAR, 0, 11, MPI_COMM_WORLD);
        }
    }

    // Liberar la imagen completa en el proceso 0.
    if(myrank == 0){
        for(int i = 0 ; i < nfilas ; i++) free(m[i]);
        free(m);
    }

    // Liberar las filas locales en cada proceso.
    for(int i = 0 ; i < filas ; i++) free(m_local[i]);
    free(m_local);

    // Finalizar MPI.
    MPI_Finalize();
    return 0;
}