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
