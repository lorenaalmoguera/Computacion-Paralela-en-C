# Ejemplos de OpenMP

## Cuestión 1. Máximos y mínimos de una matriz (2,5 puntos)

Implementa un código paralelo usando OpenMP que trabaje con una matriz cuadrada de enteros llamada «Mat», de tamaño $4000 \times 4000$. El programa debe realizar las siguientes operaciones en diferentes regiones paralelas.

1. Obtener el máximo y el mínimo de la matriz **con automatizadores**.
2. Obtener el máximo de cada columna **sin automatizadores**.
3. Obtener el máximo de cada fila **con automatizadores**.
4. Obtener una nueva matriz de valores de tipo `float` mediante la siguiente expresión.

```c
Mfloat[i][j] = Mint[i][j] / max(fmax[i], cmax[j]);
```

## Cuestión 2. Máximos por columnas y suma por filas

Implementa un código usando OpenMP que trabaje con una matriz cuadrada llamada `matriz_or` de 1000 filas y 1000 columnas. El programa debe realizar las siguientes operaciones en diferentes regiones paralelas.

1. Calcular el mayor valor positivo de cada una de las primeras 500 columnas y almacenarlo en memoria **con automatizadores**.
2. Calcular el mayor valor negativo de cada una de las últimas 500 columnas y almacenarlo en memoria **sin automatizadores**.
3. Sumar a todos los elementos de las primeras 250 filas la suma de todos los valores obtenidos en el punto 1 **con automatizadores**.
4. Obtener el mayor valor de los obtenidos en el punto 2 **sin automatizadores**.

El resultado de los puntos 1 y 2 se almacena en un vector.

## Cuestión 3. Producto interno y multiplicación por un vector

Implementa un código usando OpenMP que trabaje con tres vectores $v_1$, $v_2$ y $v_3$. Los vectores $v_1$ y $v_2$ tienen 500 elementos cada uno y $v_3$ tiene 200 elementos.

El programa debe calcular el producto interno de $v_1$ y $v_2$ y multiplicar el resultado por $v_3$.

$$
\langle v_1,v_2\rangle \cdot v_3
$$

El número de procesos puede ser cualquiera de 1 a 12.

- **A.** Usando automatizadores en una región paralela.
- **B.** Sin usar automatizadores en otra región paralela.

Debe comprobarse que los resultados de A y B sean iguales.

### Fórmula del producto interno

$$
\langle x,y\rangle = \sum_{i=1}^{n} x_i y_i
= x_1 y_1 + x_2 y_2 + \cdots + x_n y_n
$$
