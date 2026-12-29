# EP47 · Ejercicios varios de MPI en C

Adaptación para practicar las cuestiones de OpenMP de los episodios 42, 43 y 44. Las restricciones de comunicación y los datos de prueba son propuestas de repaso.

## Condiciones comunes

- Resuelve cada cuestión en un programa independiente. Utiliza entre 1 y 12 procesos, incluido P0. El proceso 0 participa en el cálculo.
- Solo P0 dispone inicialmente de los datos completos. El resto de los procesos reserva espacio para su parte y los resultados auxiliares que necesite. Evita replicar la matriz completa.
- Reparte el trabajo de forma equilibrada aunque el número de elementos no sea divisible entre el número de procesos. Mantén el orden original al reunir los resultados.
- En los apartados de **comunicación punto a punto** usa `MPI_Send` y `MPI_Recv`. En los de **comunicación colectiva** elige las colectivas estudiadas en clase.
- Antes de programar, dibuja el reparto para 3 procesos y anota qué necesita conocer cada uno. Distingue el número de filas del número de elementos que viajan en cada mensaje.

## Cuestión 1 · Máximos, mínimos y normalización

El proceso 0 dispone de una matriz cuadrada `Mat` de 4000 × 4000 enteros estrictamente positivos. La matriz se ha reservado por filas con un puntero doble y sus filas no tienen por qué estar contiguas.

1. Distribuye filas completas mediante **comunicación punto a punto**. Cada proceso conservará sus filas hasta terminar el ejercicio.
2. Obtén el máximo y el mínimo globales mediante **comunicaciones colectivas**. P0 debe mostrar ambos valores.
3. Calcula el máximo de cada columna. Combina los resultados parciales mediante **comunicación punto a punto** y haz que todos los procesos dispongan de los 4000 máximos de columna.
4. Calcula el máximo de cada fila local. Reúne en P0 el vector de máximos de fila mediante **comunicación colectiva**.
5. Cada proceso obtiene su parte de una nueva matriz de tipo `float`. Para cada elemento divide su valor por el mayor entre el máximo de su fila y el máximo de su columna.

```text
Mfloat[i][j] = Mat[i][j] / max(max_fila[i], max_columna[j])
```

6. Reúne en P0 la matriz resultante mediante comunicación punto a punto y guárdala por filas en `normalizada.bin` como valores de tipo `float`.

<details>
<summary>Comprobación a mano con una matriz de 3 × 3 y dos procesos</summary>

```text
Mat             Máximos de fila       Mfloat (redondeada)
2  8  4                8               0.250  0.889  0.500
6  3  1                6               1.000  0.333  0.167
3  9  5                9               0.333  1.000  0.556
```

Máximos de columna = [6, 9, 5]. Mínimo global = 1. Máximo global = 9.
En la primera fila, el 8 se divide entre 9. En la segunda, el 3 se divide entre 9 y el 1 entre 6.

</details>

## Cuestión 2 · Extremos por columnas y actualización de filas

P0 dispone de una matriz `matriz_or` de 1000 × 1000 valores de tipo `double`. Cada una de las primeras 500 columnas contiene al menos un positivo y cada una de las últimas 500 contiene al menos un negativo.

Distribuye filas completas con **comunicaciones colectivas**. Puedes utilizar un búfer contiguo para el reparto. Conserva una única matriz original en P0.

1. Obtén mediante **comunicaciones colectivas** el mayor positivo de cada una de las columnas 0 a 499.
2. Obtén mediante **comunicación punto a punto** el mayor negativo de cada una de las columnas 500 a 999. Se entiende por mayor negativo el más próximo a cero. Un bloque local puede carecer de negativos en una columna.
3. Guarda los resultados anteriores en P0 en un único vector de 1000 posiciones. La posición j corresponde a la columna j.
4. Calcula una sola vez la suma de los 500 resultados del primer apartado. Mediante **comunicación colectiva**, haz que todos los procesos conozcan esa suma. Añádela a cada elemento de las filas globales 0 a 249, incluidas sus 1000 columnas. Las demás filas deben conservar su valor.
5. Reparte entre los procesos los 500 resultados negativos y obtén su máximo mediante **comunicación punto a punto**. P0 mostrará el resultado.
6. Reúne la matriz modificada en P0 mediante **comunicación colectiva**. Guarda el vector en `extremos.bin` y la matriz por filas en `actualizada.bin`, ambos en formato binario de tipo `double`.

<details>
<summary>Comprobación a mano con una matriz de 4 × 4 y tres procesos</summary>

Usa dos columnas por mitad y actualiza la primera fila.

```text
Original                Resultado
 2   5  -8   3          15  18   5  16
 7  -1  -2  -9           7  -1  -2  -9
 1   6   4  -3           1   6   4  -3
-4   2  -6  -7          -4   2  -6  -7
```

Vector = [7, 6, -2, -3]. Suma = 13. Mayor negativo = -2. Los extremos se calculan sobre la matriz original.

</details>

## Cuestión 3 · Producto interno y multiplicación por un vector

P0 dispone de tres vectores de tipo `double`. Los vectores `v1` y `v2` tienen 500 componentes cada uno y `v3` tiene 200.

Calcula el producto interno de los dos primeros vectores y multiplica cada componente del tercero por el escalar obtenido.

```text
s = v1[0] * v2[0] + ... + v1[499] * v2[499]
resultado[i] = s * v3[i]       para 0 <= i < 200
```

Implementa ambas versiones en el mismo programa, partiendo de los mismos datos originales.

- **A. Solo colectivas.** Reparte los vectores, calcula el producto interno en paralelo, comunica el escalar a todos los procesos, multiplica los tramos de v3 y reúne el vector resultante en P0.
- **B. Solo punto a punto.** Repite el cálculo completo con envíos y recepciones. Cada proceso debe recibir únicamente los componentes que necesita. No reutilices el escalar de A.

P0 debe comparar las 200 componentes de ambos resultados. Considera que dos valores coinciden si su diferencia absoluta es menor o igual que 0,000001. Muestra si coinciden y, en caso contrario, el primer índice distinto y los dos valores.

<details>
<summary>Comprobación a mano con tres procesos</summary>

```text
v1 = [1, 2, 3, 4, 5]
v2 = [2, 0, 1, 3, 1]
v3 = [2, -1, 0, 3]
```

El producto interno vale 22. Ambas versiones deben dar [44, -22, 0, 66]. Si asignas los sobrantes a los primeros procesos, los tamaños son [2, 2, 1] para los dos primeros vectores y [2, 1, 1] para el tercero.

</details>

## Pruebas de repaso

Ejecuta cada programa con 1, 3, 7 y 12 procesos. Comprueba que el resultado coincide con el de un proceso dentro de la precisión utilizada.

- ¿Qué significa una unidad de desplazamiento en el reparto de la matriz y en el de los máximos por fila?
- Si a un proceso le corresponde la fila local 0, ¿cómo averiguas si debes sumarle el escalar de la cuestión 2?
- En la cuestión 3, ¿por qué necesitas calcular dos repartos aunque uses el mismo número de procesos?

