# EP38 · Extensión simétrica en una imagen con OpenMP

En [P2_T3_sin_auto_ext.c](P2_T3_sin_auto_ext.c) queremos aplicar el filtro de 3 × 3 a **todos los píxeles**, incluidas las esquinas. En la [versión anterior](P2_T3_sin_auto.c) copiábamos el borde sin filtrarlo.

## 1. ¿Qué hacemos cuando falta un vecino?

Imagina una fila de cuatro píxeles. Colocamos un espejo justo fuera de cada extremo. El píxel más cercano al espejo aparece repetido al otro lado.

```text
Índice imaginario    -1 │  0   1   2   3 │  4
Valor                10 │ 10  20  30  40 │ 40
Índice que leemos     0 │  0   1   2   3 │  3
```

Seguimos el criterio del ejercicio P1_T8 de MPI, que repite el píxel del borde. Como el filtro de esta tarea solo alcanza un vecino en cada dirección, basta con simular una fila o columna adicional por cada lado.

## 2. ¿Cómo queda la imagen completa?

Para una imagen de 4 × 4, el marco que imaginamos alrededor de los píxeles originales queda así.

```text
          j     0    1    2    3
            ┌────────────────────┐
         10 │  10   20   30   40 │  40
       ─────┼────────────────────┼─────
i = 0    10 │  10   20   30   40 │  40
i = 1    50 │  50   60   70   80 │  80
i = 2    90 │  90  100  110  120 │ 120
i = 3   130 │ 130  140  150  160 │ 160
       ─────┼────────────────────┼─────
        130 │ 130  140  150  160 │ 160
            └────────────────────┘
```

En MPI reservamos espacio para el marco. Aquí la matriz original sigue midiendo `n × n`. Para simular ese marco basta con decidir qué fila y qué columna consultar.

## 3. ¿Qué hacen los cuatro if?

Primero calculamos los índices de los vecinos como si el píxel estuviera en el interior.

```c
int arriba = i-1;
int abajo = i+1;
int izquierda = j-1;
int derecha = j+1;
```

Después corregimos los índices que quedarían fuera de la imagen, antes de leer la matriz.

```c
if(i == 0) arriba = 0;
if(i == n-1) abajo = n-1;
if(j == 0) izquierda = 0;
if(j == n-1) derecha = n-1;
```

| Posición del píxel | Vecino que falta | Índice que usamos |
|---|---|---|
| Primera fila | Superior | Fila 0 |
| Última fila | Inferior | Fila n−1 |
| Primera columna | Izquierdo | Columna 0 |
| Última columna | Derecho | Columna n−1 |

**¿Por qué son independientes?** En la esquina superior izquierda se cumplen dos condiciones a la vez. Hay que corregir tanto `arriba` como `izquierda`. Con una única cadena de `if / else if` solo se ejecutaría la primera corrección.

## 4. Ejemplo resuelto · La esquina superior izquierda

El píxel `m[0][0]` vale 10. Al sustituir `i = 0` y `j = 0`, obtenemos estos índices.

| Variable | Antes de los if | Después de los if |
|---|---:|---:|
| arriba | −1 | 0 |
| abajo | 1 | 1 |
| izquierda | −1 | 0 |
| derecha | 1 | 1 |

Por ejemplo, el vecino superior izquierdo se lee como `m[arriba][izquierda]`, que ahora es `m[0][0]`. El vecino superior derecho se lee como `m[arriba][derecha]`, que es `m[0][1]`.

```text
Posiciones consultadas          Valores          Pesos       Productos
m[0][0]  m[0][0]  m[0][1]       10  10  20       1  2  1      10  20  20
m[0][0]  m[0][0]  m[0][1]       10  10  20       2  4  2      20  40  40
m[1][0]  m[1][0]  m[1][1]       50  50  60       1  2  1      50 100  60
```

Los productos suman 360 y los pesos suman 16. La media ponderada es **360 / 16 = 22,5**. Al guardar el resultado en un `unsigned char` se descarta la parte decimal y queda **22**.

| Versión | Resultado en la esquina |
|---|---|
| Sin extensión, conservando el borde | 10 |
| Con extensión simétrica | 22 |

## 5. ¿Cómo se traduce al código?

El filtro mantiene los mismos pesos en toda la imagen. Solo cambian los índices que calculamos antes de aplicarlo.

```c
m_parcial[i-inicio][j] = conv * (
    m[arriba][izquierda] + 2*m[arriba][j] + m[arriba][derecha] +
    2*m[i][izquierda] + 4*m[i][j] + 2*m[i][derecha] +
    m[abajo][izquierda] + 2*m[abajo][j] + m[abajo][derecha]
);
```

En un píxel interior ninguno de los cuatro `if` se cumple. Por ejemplo, para `m[2][2]` en la imagen de 4 × 4 se consultan las filas 1, 2 y 3 y las columnas 1, 2 y 3.

## 6. ¿Qué ocurre entre dos hilos?

Supón que repartimos la imagen de 4 × 4 entre dos hilos.

```text
Fila 0   Hilo 0
Fila 1   Hilo 0   ← Aquí está el vecino superior de m[2][1]
Fila 2   Hilo 1   ← El hilo 1 empieza aquí
Fila 3   Hilo 1
```

Para calcular `m[2][1]`, el hilo 1 tiene `inicio = 2`. Aunque sea su primera fila, **la fila 2 es interior a la imagen**. Por eso lee la fila 1 de la matriz compartida y guarda el resultado en `m_parcial[2-2][1]`, es decir, en `m_parcial[0][1]`.

- Para decidir si hay que reflejar un vecino usamos los límites de la imagen, 0 y `n-1`.
- Para guardar el resultado privado usamos la fila local `i-inicio`.
- La primera barrera evita que se sobrescriban píxeles que otro hilo todavía necesita leer. La segunda garantiza que la imagen esté completa antes de que el hilo maestro la escriba en el fichero.

Puedes repasar la diferencia entre posición global y local en [Cómo leer los índices de la convolución](explicacion_indices.md).
