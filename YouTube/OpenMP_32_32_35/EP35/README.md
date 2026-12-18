# EP35 · OpenMP en C paso a paso

Cada programa es independiente. Los datos se generan en main. No hay que pasar argumentos. En Ubuntu o WSL, abre una terminal en esta carpeta. Para empezar sin ver las soluciones, intenta resolver los retos de la lista.

- [01 · Repartir ocho iteraciones](01_reparto.c) — Guarda el identificador del hilo que procesa cada índice del 0 al 7. Usa bloques de una iteración y cuatro hilos.
- [02 · Sumar sin automatizadores](02_suma_manual.c) — Suma los enteros del 0 al 99. Calcula a mano los límites de cada hilo y combina sus resultados sin omp for ni reduction.
- [03 · Sumar con atomic](03_suma_atomic.c) — Reparte los 100 elementos con parallel for y protege cada suma mediante atomic.
- [04 · Sumar con critical](04_suma_critical.c) — Reparte el bucle con omp for. Acumula en privado y entra una sola vez por hilo en critical.
- [05 · Sumar con reduction](05_suma_reduction.c) — Suma el mismo vector dejando que OpenMP reparta las iteraciones y combine los parciales.
- [06 · Una variable global por hilo](06_threadprivate.c) — Inicializa la global fp a 20. Antes de crear el equipo, cambia la copia del hilo inicial a 14. Dentro, suma id + 1 a cada copia.
- [07 · Copiar el valor de entrada con copyin](07_copyin.c) — Repite el ejercicio 06 añadiendo copyin(fp). Comprueba de dónde sale el 15 final.
- [08 · Repartir un valor desde single](08_copyprivate.c) — Haz que un único hilo asigne 100 a su variable privada y que todos reciban ese valor. Después, cada hilo suma su identificador.
- [09 · Distinguir firstprivate y lastprivate](09_first_last.c) — Cada hilo empieza con base 10. Calcula base + i para i de 0 a 7 y conserva fuera el resultado de la última iteración secuencial.
- [10 · Producto escalar de dos formas](10_producto.c) — Para diez elementos, inicializa a[i] = i y b[i] = 2*i. Calcula el producto escalar con reduction y luego con acumulación manual. Mantén bloques de dos.

## Guion para grabar

Empieza preguntando quién ejecuta cada iteración. Compara los programas 02 a 05 sin cambiar los datos. Después pregunta qué valor ve cada hilo en 06 y 07 antes de ejecutar. Cierra con el producto escalar de la teoría.

| Programa | Reparto | Cómo se obtiene el total con cuatro hilos |
|---|---|---|
| 02 | Límites calculados en C | El hilo 0 suma cuatro parciales tras la barrera |
| 03 | omp for combinado con parallel | 100 actualizaciones atómicas |
| 04 | omp for | Cuatro entradas en critical |
| 05 | omp for combinado con parallel | OpenMP combina las copias con reduction |

El reparto y la acumulación son decisiones distintas. Por ejemplo, en 04 OpenMP reparte el bucle y nosotros programamos la suma de parciales. Contar sincronizaciones ayuda a explicar el coste, pero para comparar tiempos habría que medirlos.

## Antes de ejecutar

En los comandos, gcc compila C, -fopenmp activa OpenMP y -o indica el nombre del ejecutable. ./ lanza el programa de la carpeta actual. num_threads(4) solicita cuatro hilos. Las salidas se explican para ese equipo. El orden de los mensajes puede variar.

## 01 · Repartir ocho iteraciones

Guarda el identificador del hilo que procesa cada índice del 0 al 7. Usa bloques de una iteración y cuatro hilos.

```bash
gcc -fopenmp 01_reparto.c -o 01_reparto
./01_reparto
```

**Qué observar** — `Hilos = 0 1 2 3 0 1 2 3`

Cada iteración escribe en una posición diferente. Al imprimir después de la región vemos el reparto en orden de índice, aunque el orden de ejecución varíe.

**Para practicar** — Cambia el bloque a 2. ¿Por qué aparece 0 0 1 1 2 2 3 3?

## 02 · Sumar sin automatizadores

Suma los enteros del 0 al 99. Calcula a mano los límites de cada hilo y combina sus resultados sin omp for ni reduction.

```bash
gcc -fopenmp 02_suma_manual.c -o 02_suma_manual
./02_suma_manual
```

**Qué observar** — `Suma = 4950`

Con cuatro hilos, los tramos son 0–24, 25–49, 50–74 y 75–99. Los parciales son 300, 925, 1550 y 2175. El límite superior de cada tramo queda fuera. La barrera garantiza que el hilo 0 lea los cuatro parciales ya escritos.

**Para practicar** — Prueba con 101 elementos. El último tramo incluye el 100 y el resultado pasa a 5050.

## 03 · Sumar con atomic

Reparte los 100 elementos con parallel for y protege cada suma mediante atomic.

```bash
gcc -fopenmp 03_suma_atomic.c -o 03_suma_atomic
./03_suma_atomic
```

**Qué observar** — `Suma = 4950`

La expresión suma += datos[i] lee, suma y escribe. Dos hilos podrían leer el mismo valor y perder una actualización. atomic protege esa actualización. Se ejecuta 100 veces.

**Para practicar** — ¿Qué dato se comparte y qué índice es privado?

## 04 · Sumar con critical

Reparte el bucle con omp for. Acumula en privado y entra una sola vez por hilo en critical.

```bash
gcc -fopenmp 04_suma_critical.c -o 04_suma_critical
./04_suma_critical
```

**Qué observar** — `Suma = 4950`

Con cuatro hilos se entra cuatro veces en la región crítica. Cada hilo suma en su variable local y espera su turno solo para incorporar su resultado al total.

**Para practicar** — ¿Cuántas entradas en critical habría si lo colocases dentro del bucle?

## 05 · Sumar con reduction

Suma el mismo vector dejando que OpenMP reparta las iteraciones y combine los parciales.

```bash
gcc -fopenmp 05_suma_reduction.c -o 05_suma_reduction
./05_suma_reduction
```

**Qué observar** — `Suma = 4950`

parallel for crea el equipo y reparte el trabajo. reduction(+:suma) crea acumuladores privados inicializados a cero y combina las aportaciones con el valor original de suma.

**Para practicar** — Inicializa suma a 10. Obtendrás 4960 porque el valor inicial se incorpora una sola vez.

## 06 · Una variable global por hilo

Inicializa la global fp a 20. Antes de crear el equipo, cambia la copia del hilo inicial a 14. Dentro, suma id + 1 a cada copia.

```bash
gcc -fopenmp 06_threadprivate.c -o 06_threadprivate
./06_threadprivate
```

**Qué observar** — `Fuera = 15`

El hilo 0 parte de 14 y los demás de la inicialización global, 20. Los resultados por identificador son 15, 22, 23 y 24. Cada hilo escribe en su copia.

**Para practicar** — Prueba con los mismos valores iniciales del ejercicio 06 y añade copyin(fp). ¿Qué cambia en los hilos 1, 2 y 3?

## 07 · Copiar el valor de entrada con copyin

Repite el ejercicio 06 añadiendo copyin(fp). Comprueba de dónde sale el 15 final.

```bash
gcc -fopenmp 07_copyin.c -o 07_copyin
./07_copyin
```

**Qué observar** — `Fuera = 15`

Volvemos al ejemplo del vídeo. La global empieza en 20 y el hilo inicial la cambia a 14 antes de entrar. copyin propaga el 14. Se obtienen 15, 16, 17 y 18. Fuera continúa el hilo 0 con su 15, incluso si el hilo 3 termina el último.

**Para practicar** — Cambia la asignación de main a 30. Con copyin saldrán 31, 32, 33 y 34.

## 08 · Repartir un valor desde single

Haz que un único hilo asigne 100 a su variable privada y que todos reciban ese valor. Después, cada hilo suma su identificador.

```bash
gcc -fopenmp 08_copyprivate.c -o 08_copyprivate
./08_copyprivate
```

**Qué observar** — `Hilo 3 = 103`

single lo ejecuta un solo hilo, que puede ser cualquiera. Al salir del bloque, copyprivate transmite su valor a las demás copias. Después cada hilo modifica la suya. Salen 100, 101, 102 y 103, en cualquier orden.

**Para practicar** — Cambia 100 por 200. ¿Qué valor imprime el hilo 2?

## 09 · Distinguir firstprivate y lastprivate

Cada hilo empieza con base 10. Calcula base + i para i de 0 a 7 y conserva fuera el resultado de la última iteración secuencial.

```bash
gcc -fopenmp 09_first_last.c -o 09_first_last
./09_first_last
```

**Qué observar** — `Ultimo = 17`

firstprivate inicializa la copia de base de cada hilo. lastprivate devuelve el valor de la iteración 7 aunque otra termine más tarde. Con bloques de dos y cuatro hilos, el hilo 3 procesa los índices 6 y 7.

**Para practicar** — Cambia a schedule(static, 1). ¿Por qué sigue saliendo 17?

## 10 · Producto escalar de dos formas

Para diez elementos, inicializa a[i] = i y b[i] = 2*i. Calcula el producto escalar con reduction y luego con acumulación manual. Mantén bloques de dos.

```bash
gcc -fopenmp 10_producto.c -o 10_producto
./10_producto
```

**Qué observar** — `Con reduction = 570, sin reduction = 570`

Con cuatro hilos, el hilo 0 recibe 0, 1, 8 y 9. Aporta 0 + 2 + 128 + 162 = 292. Los demás aportan 26, 82 y 170. Ambas versiones usan el mismo reparto para aislar el efecto de la combinación.

**Para practicar** — Prueba bloques de una iteración en ambos bucles. Cambian los parciales y el total sigue siendo 570.


## Ejecutar la serie completa

Desde Ubuntu, ejecuta **bash probar.sh** en esta carpeta. El guion compila cada ejemplo, lo ejecuta y retira el binario temporal. OMP_DYNAMIC=false desactiva el ajuste dinámico del tamaño del equipo. En el ejemplo 02 se mantiene master como en clase. GCC 16 puede avisar de que esa directiva está obsoleta.
