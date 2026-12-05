# Tarea 4

Se debe desarrollar un programa paralelo usando **MPI** que procese una matriz de **n filas × m columnas**. Ambas dimensiones se pasan por parámetro.

El **proceso 0** genera la matriz. Los datos son de tipo **entero** y la matriz se referencia con un **puntero doble**, por lo que las filas no se almacenan necesariamente de forma contigua en memoria.

El resultado es un **vector con la media de cada columna**. El **proceso 0** guarda el vector en un **fichero binario**.
