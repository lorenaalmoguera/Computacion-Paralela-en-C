# EP38 · Cómo leer los índices de la convolución

En `m[i][j]`, **el primer índice indica la fila y el segundo, la columna**. Ambos empiezan en 0. Para filtrar un píxel, el hilo lee nueve valores de la imagen original `m` y guarda un solo resultado en su matriz privada `m_parcial`.

![Ejemplo de convolución con un píxel central de valor 90](explicacion_indices.png)

## 1. ¿Cómo encuentro los ocho vecinos?

Imagina que estás en `m[2][2]`. Para subir una fila, resta 1 a `i`. Para bajar, suma 1. Para ir a la izquierda, resta 1 a `j`. Para ir a la derecha, suma 1.

| Fila | Izquierda | Misma columna | Derecha |
|---|---|---|---|
| Superior | `m[i-1][j-1]` | `m[i-1][j]` | `m[i-1][j+1]` |
| Actual | `m[i][j-1]` | **`m[i][j]`** | `m[i][j+1]` |
| Inferior | `m[i+1][j-1]` | `m[i+1][j]` | `m[i+1][j+1]` |

Al sustituir `i = 2` y `j = 2`, las nueve posiciones quedan así.

```text
m[1][1]   m[1][2]   m[1][3]
m[2][1]   m[2][2]   m[2][3]
m[3][1]   m[3][2]   m[3][3]
```

Por ejemplo, `m[i-1][j+1]` es `m[1][3]`. Hemos subido una fila y avanzado una columna hacia la derecha.

## 2. ¿Cómo pasa el píxel de 90 a 30?

Cada posición tiene un peso. Multiplicamos cada píxel por el peso que ocupa su misma posición.

```text
Valores           Pesos          Productos
10  10  10        1  2  1         10   20  10
10  90  10        2  4  2         20  360  20
10  10  10        1  2  1         10   20  10
```

Los productos suman 480. Los pesos suman 16, así que la media ponderada es **480 / 16 = 30**. En el código, multiplicar por `conv` equivale a dividir entre 16 porque `conv = 1.0 / 16.0`.

Al avanzar el bucle de columnas, `j` pasa de 2 a 3. Ahora el centro es `m[2][3]` y las columnas que leemos son la 2, la 3 y la 4.

## 3. ¿Por qué guardamos en `m_parcial[i-inicio][j]`?

Cada hilo reserva únicamente las filas que le corresponden, pero reserva **todas las columnas**. Por eso se ajusta la fila y se mantiene la columna.

Supón que al hilo le corresponden las filas 2 y 3 de una imagen de 5 × 5. Entonces `inicio = 2`, `fin = 4` y su matriz privada tiene 2 filas y 5 columnas. El bucle usa `i < fin`, así que la fila 4 queda fuera del tramo.

| Píxel que filtramos | Fila local | Dónde guardamos el resultado |
|---|---|---|
| `m[2][2]` | `2 - 2 = 0` | `m_parcial[0][2]` |
| `m[2][3]` | `2 - 2 = 0` | `m_parcial[0][3]` |
| `m[3][2]` | `3 - 2 = 1` | `m_parcial[1][2]` |

Para el píxel del ejemplo, la asignación equivale a `m_parcial[0][2] = 30;`. Mientras los hilos siguen filtrando, `m[2][2]` conserva el 90 original.

## 4. ¿Qué pasa en los bordes?

```c
if(i == 0 || i == n-1 || j == 0 || j == n-1){
    m_parcial[i-inicio][j] = m[i][j];
}
```

En esta versión sin extensión simétrica copiamos el borde exterior sin modificarlo. Por ejemplo, si `i = 0`, consultar la fila superior implicaría acceder a `m[-1][j]`, que queda fuera de la imagen.

**La primera fila del hilo puede ser una fila interior de la imagen.** Aunque el hilo empiece en la fila 2, puede leer la fila 1 de `m` porque la imagen original es compartida. Por eso el borde se comprueba con `i == 0` y no con `i == inicio`.

## 5. ¿Cuándo podemos copiar el resultado a la imagen original?

Si reutilizamos `m` para guardar la imagen filtrada, todos los hilos deben terminar de leer los píxeles originales antes de que cualquiera los sobrescriba. Dentro de la región paralela, después de calcular todas las filas locales, hacemos lo siguiente.

```c
#pragma omp barrier

for(int i = inicio ; i < fin ; i++){
    for(int j = 0 ; j < n ; j++){
        m[i][j] = m_parcial[i-inicio][j];
    }
}
```

Ahora sí, el 30 de `m_parcial[0][2]` sustituye al 90 de `m[2][2]`.
