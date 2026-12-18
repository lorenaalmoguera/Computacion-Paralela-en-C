# CUDA · Organización de los hilos y lanzamiento de kernels

**15 de diciembre · ¿Qué hay que saber?** Distinguir los recursos físicos de la GPU de la organización lógica del trabajo, calcular qué dato procesa cada hilo y seguir un programa desde la reserva de memoria hasta la recuperación del resultado.

## 1. Arquitectura y jerarquía de memoria

La CPU (*host*) prepara el trabajo y la GPU (*device*) ejecuta el código paralelo. En CUDA, la GPU se organiza en **multiprocesadores de flujo** (*Streaming Multiprocessors*, SM). Cada SM dispone de unidades de ejecución, registros, planificadores de *warps* y memoria compartida. El número de núcleos CUDA y las unidades disponibles para operaciones enteras, de precisión simple o de doble precisión varían entre generaciones.

Otras GPU tienen una organización parecida, aunque la terminología y los detalles cambian. OpenCL permite programar dispositivos de distintos fabricantes.

| Espacio de memoria | ¿Quién accede? | ¿Qué interesa para el rendimiento? |
|---|---|---|
| Registros | Un hilo | Guardan muchos de los valores temporales. Su consumo puede limitar cuántos bloques residen en un SM. |
| Local | Un hilo | Puede almacenar arrays privados o valores que no caben en registros. Reside en memoria del dispositivo y puede pasar por caché. Que sea privada no implica que sea rápida. |
| Compartida (`__shared__`) | Los hilos de un bloque | Permite reutilizar datos y evitar accesos repetidos a memoria global. Cada bloque tiene su propia zona en el SM. |
| Global | Los hilos de todos los bloques | Contiene habitualmente los vectores y matrices. Conviene que hilos consecutivos accedan a direcciones contiguas. |
| Constante (`__constant__`) | Todos los hilos, solo lectura desde el kernel | Su caché es especialmente útil cuando los hilos de un warp leen la misma dirección. |
| Textura | Los hilos que leen mediante un objeto de textura | Ofrece acceso especializado a datos con localidad espacial, por ejemplo, imágenes. |

**Pregunta de examen.** Si dos bloques se ejecutan en el mismo SM, ¿pueden intercambiar datos directamente mediante una variable `__shared__`? En el modelo básico de clase, cada bloque tiene su propia copia. Para compartir datos entre bloques se puede utilizar memoria global y separar las fases dependientes en kernels sucesivos del mismo *stream*.

## 2. Del grid al warp

Un **kernel** es una función que ejecutan muchos hilos en la GPU. Cada lanzamiento genera un **grid** de bloques. Cada bloque reúne hilos que pueden cooperar mediante memoria compartida y barreras.

- **Asignación.** Cada bloque se ejecuta en un único SM. Un SM puede mantener varios bloques residentes a la vez si dispone de recursos suficientes.
- **Inundación.** Consiste en lanzar mucho más trabajo del que puede ejecutarse simultáneamente. Así, cuando unos hilos esperan datos, el SM puede ejecutar instrucciones de otros que estén preparados.
- **Warp.** El SM organiza los hilos de cada bloque en grupos de 32. Un bloque de 320 hilos forma 10 warps. Uno de 33 forma 2, con un único hilo útil en el segundo. Elegir múltiplos de 32 suele ser conveniente, pero es válido usar otros tamaños.
- **Ocupación.** Es el cociente entre los warps residentes en un SM y el máximo de warps que admite. Si caben 64 y hay 4 bloques residentes de 320 hilos, la ocupación es `4 × 10 / 64 = 62,5 %`. También influyen los registros y la memoria compartida por bloque. Una ocupación mayor no siempre reduce el tiempo de ejecución.

**¿Qué ocurre con 8 SM y 8 bloques?** Los 8 bloques podrían ejecutarse simultáneamente. CUDA no garantiza un reparto concreto ni el orden de ejecución. Si se lanzan más bloques de los que pueden residir a la vez, los restantes esperan hasta que se liberen recursos.

### Sincronización dentro de un bloque

`__syncthreads()` es una barrera de bloque. Sirve, por ejemplo, para esperar a que todos los hilos terminen de cargar datos en memoria compartida antes de que otros los lean. Incluye a los distintos warps del bloque. Si aparece dentro de un condicional, todos los hilos del bloque deben tomar la misma decisión sobre si alcanzan esa barrera.

## 3. ¿Qué elemento procesa cada hilo?

Las dimensiones se escriben en el orden **(x, y, z)**. En matrices usaremos `x` para la columna e `y` para la fila. Los índices empiezan en cero.

| Variable del kernel | Tipo | Significado |
|---|---|---|
| `gridDim` | `dim3` | Número de bloques en cada dimensión del grid. |
| `blockDim` | `dim3` | Número de hilos en cada dimensión del bloque. |
| `blockIdx` | `uint3` | Coordenadas del bloque dentro del grid. |
| `threadIdx` | `uint3` | Coordenadas del hilo dentro de su bloque. |

Al construir un `dim3`, las dimensiones omitidas valen 1. El producto de las dimensiones del bloque debe respetar el límite de la GPU y del kernel. Un límite habitual es 1024 hilos por bloque.

### Ejemplo 2D resuelto

```cpp
dim3 grid(3, 2);    // 3 columnas y 2 filas de bloques
dim3 bloque(3, 5);  // 3 columnas y 5 filas de hilos por bloque
```

Se lanzan **6 bloques × 15 hilos = 90 hilos**. Cubren una matriz de 10 filas y 9 columnas. Los bloques pequeños facilitan el dibujo.

![El hilo (2, 3) del bloque (1, 0) procesa la fila 3 y la columna 5.](figuras_15_diciembre/indices_2d.svg)

```cpp
int x = blockIdx.x * blockDim.x + threadIdx.x;
int y = blockIdx.y * blockDim.y + threadIdx.y;
if (x < columnas && y < filas) {
    size_t i = (size_t)y * columnas + x;
    salida[i] = a[i] + b[i];
}
```

En C, una matriz almacenada por filas se recorre primero por columnas dentro de cada fila. Por ejemplo, para una matriz de 2 × 3, la posición lineal se calcula con `fila * 3 + columna`.

| Fila / columna | 0 | 1 | 2 |
|---|---:|---:|---:|
| 0 | 0 | 1 | 2 |
| 1 | 3 | 4 | 5 |

### Vectores grandes

Para procesar un elemento por hilo en una dimensión, se redondea hacia arriba el número de bloques. Con 1000 elementos y 256 hilos por bloque se lanzan 4 bloques, es decir, 1024 hilos. La condición `i < n` evita que los últimos 24 accedan fuera del vector.

Para miles de millones de elementos también se puede asignar **más de un elemento a cada hilo**. El salto entre dos posiciones del mismo hilo es el número total de hilos del grid 1D.

```cpp
__global__ void sumar(const float *a, const float *b, float *c, size_t n) {
    size_t inicio = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
    size_t salto = (size_t)gridDim.x * blockDim.x;
    for (size_t i = inicio; i < n; i += salto)
        c[i] = a[i] + b[i];
}
```

Con 4 hilos y 10 elementos, el hilo 0 procesa las posiciones 0, 4 y 8. Para 10 000 millones de elementos se necesitan índices de 64 bits y memoria suficiente. Si los vectores no caben en la GPU, se procesan por partes.

**Cuidado con las dependencias.** En la expresión de clase `V2[r] -= V1[i] + V2[i]` hay que conocer la relación entre `r` e `i`. Si varios hilos actualizan la misma posición, o uno lee la posición que otro modifica, puede aparecer una condición de carrera.

## 4. Funciones, variables y lanzamiento

| Calificador de función | ¿Desde dónde se llama? | ¿Dónde se ejecuta? |
|---|---|---|
| `__host__` | CPU | CPU. Es el caso predeterminado de una función ordinaria. |
| `__device__` | GPU | GPU. Un hilo la llama como función auxiliar. |
| `__global__` | Normalmente desde la CPU | GPU. Define un kernel que devuelve `void` y se lanza con `<<<...>>>`. |

El compilador utiliza estos calificadores para distinguir el código de CPU del de GPU. Una función auxiliar marcada `__host__ __device__` puede compilarse para ambos.

En una **declaración de variable**, `__device__` por sí solo sitúa la variable en memoria global del dispositivo. `__constant__` y `__shared__` seleccionan los espacios descritos al principio.

```cpp
kernel<<<grid, bloque, bytesShared, stream>>>(argumentos);
```

| Parámetro | Significado |
|---|---|
| `grid` | Dimensiones del grid en bloques. |
| `bloque` | Dimensiones de cada bloque en hilos. |
| `bytesShared` | Bytes de memoria compartida **dinámica por bloque**. Por defecto, 0. La memoria compartida estática se declara aparte. |
| `stream` | Cola de ejecución. Por defecto, 0. |

Las operaciones del mismo *stream* se ejecutan en orden. Las de distintos *streams* pueden solaparse si las dependencias y el hardware lo permiten. Como en una comunicación no bloqueante de MPI, recuperar el control en la CPU no implica que el trabajo haya terminado.

## 5. Primer programa y compilación

Los archivos CUDA utilizan la extensión `.cu`. Para compilar con el CUDA Toolkit y ejecutar desde PowerShell en un equipo con GPU NVIDIA compatible y su controlador instalado:

```powershell
nvcc cudaej1.cu -o cudaej.exe
.\cudaej.exe
```

El ejemplo de clase con `-arch sm_13` corresponde a una arquitectura antigua. Para elegir una arquitectura explícitamente, debe estar admitida por la versión instalada de `nvcc`. El siguiente programa usa la API de ejecución de CUDA (*Runtime API*).

```cpp
#include <cstdio>
#include <cuda_runtime.h>

__global__ void primer_kernel() {
    // Vacío a propósito. El mensaje lo imprime la CPU.
}

int main() {
    int dispositivos = 0;
    cudaError_t estado = cudaGetDeviceCount(&dispositivos);
    if (estado != cudaSuccess || dispositivos == 0) {
        std::fprintf(stderr, "No hay una GPU CUDA disponible. %s\n",
                     estado == cudaSuccess ? "" : cudaGetErrorString(estado));
        return 1;
    }

    primer_kernel<<<1, 1, 0, 0>>>();
    estado = cudaGetLastError();                // Comprueba el lanzamiento
    if (estado == cudaSuccess)
        estado = cudaDeviceSynchronize();     // Espera y comprueba la ejecución

    if (estado != cudaSuccess) {
        std::fprintf(stderr, "%s\n", cudaGetErrorString(estado));
        return 1;
    }
    std::printf("GPU disponibles: %d\nHola, mundo\n", dispositivos);
    return 0;
}
```

**¿Cuántos hilos se generan?** Un bloque de un hilo, es decir, un hilo en total. El lanzamiento equivale a `primer_kernel<<<1, 1>>>()`. El número de GPU disponibles no multiplica el número de hilos.

En clase también aparecen `cuInit(0)` y `cuDeviceGetCount(&dispositivos)`. Pertenecen a la *Driver API* (`<cuda.h>`, enlace con `-lcuda`). En este ejemplo, `cudaGetDeviceCount` permite consultar los dispositivos desde la *Runtime API* sin llamar explícitamente a `cuInit`.

## 6. Reserva, transferencias y liberación de memoria

![La CPU envía los vectores de entrada, la GPU calcula el resultado y la CPU lo recupera.](figuras_1_diciembre/flujo_host_device.png)

En el modelo de copias explícitas, `h_a` y `d_a` representan el mismo vector lógico en dos ubicaciones distintas. El prefijo `h_` indica memoria del host y `d_`, memoria del device.

| Paso | Operación para sumar dos vectores |
|---|---|
| 1. Preparar | Reservar e inicializar `h_a` y `h_b`. Reservar `h_c` para el resultado. |
| 2. Reservar en la GPU | Llamar a `cudaMalloc` para `d_a`, `d_b` y `d_c`. Cada vector de `float` ocupa `n * sizeof(float)` bytes. |
| 3. Enviar entradas | `cudaMemcpy(d_a, h_a, bytes, cudaMemcpyHostToDevice)` y lo mismo para `b`. |
| 4. Calcular | Lanzar `sumar<<<grid, bloque>>>(d_a, d_b, d_c, n)` con una configuración 1D y comprobar los errores. |
| 5. Recuperar | `cudaMemcpy(h_c, d_c, bytes, cudaMemcpyDeviceToHost)` para leer el resultado en la CPU. |
| 6. Liberar | Usar `cudaFree` para cada reserva de la GPU y liberar las reservas de la CPU con el mecanismo correspondiente. |

**Para recordar.** En `cudaMemcpy(destino, origen, bytes, dirección)` el destino va primero. No hace falta enviar `h_c` a la GPU si el kernel sobrescribe todos los elementos de `d_c`.

## Referencias

- [Apuntes del 1 de diciembre · Arquitectura y modelo de ejecución](1_diciembre.md)
- [NVIDIA · Escritura de kernels CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)
- [NVIDIA · Ejecución asíncrona](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/asynchronous-execution.html)
