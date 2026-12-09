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

    return 0;
}

