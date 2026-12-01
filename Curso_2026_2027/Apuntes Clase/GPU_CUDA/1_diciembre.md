# CUDA · Arquitectura y modelo de ejecución

## Arquitectura de la GPU

Una GPU reúne varios **multiprocesadores de flujo** (*Streaming Multiprocessors*, SM). Cada bloque de hilos se asigna a un SM. Esta organización básica se mantiene entre distintas generaciones de GPU, aunque cambian el número de SM y los recursos de cada uno.

La GPU actúa como acelerador para tareas que pueden repartir su trabajo entre muchos hilos. Puede dedicarse a gráficos o a cómputo general sin tener una pantalla conectada. Algunas GPU incorporan unidades especializadas, como los **RT Cores** para el trazado de rayos. La refrigeración de una tarjeta puede ser pasiva, mediante un disipador, o activa, por ejemplo, con ventiladores.

### Memoria compartida y memoria global

Cada SM dispone de **memoria compartida** de baja latencia. Cuando un bloque la utiliza, recibe una región propia que sus hilos pueden usar para intercambiar datos y reutilizar valores. Por ejemplo, al procesar una tesela de una matriz, los hilos pueden cargar sus datos desde la memoria global y reutilizarlos varias veces desde la memoria compartida. Si unos hilos van a leer valores que han escrito otros, el bloque puede usar una barrera como `__syncthreads()` entre las escrituras y las lecturas. Los hilos de todos los bloques pueden acceder a la **memoria global** de la GPU. [Guía de programación CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)

![Dos multiprocesadores con memoria compartida por bloque y una memoria global accesible desde ambos.](figuras_1_diciembre/sm_memoria.png)

## Computación heterogénea con CPU y GPU

- **Host**. La CPU y su memoria. El programa del host prepara los datos, inicia las transferencias y lanza el trabajo en la GPU.
- **Device**. La GPU y su memoria. Sus hilos ejecutan las funciones paralelas que se les asignan. Cada una de esas funciones se denomina **kernel**.

### Modelo de ejecución

En el ejemplo de una GPU discreta con copias explícitas, el flujo es el siguiente.

1. El host copia los vectores de entrada a la memoria de la GPU. En un equipo con una GPU discreta conectada por PCIe, los datos viajan por ese enlace.
2. El host lanza el kernel. Cuando las entradas están disponibles, los hilos de la GPU calculan el vector de salida y lo escriben en la memoria global.
3. El host recupera el resultado si necesita usarlo en la CPU. El programa puede leerlo en la RAM cuando termina la copia de vuelta.

![La CPU copia V1 y V2 a la GPU, lanza el kernel y recupera V3 una vez calculado.](figuras_1_diciembre/flujo_host_device.png)

Si las copias y el lanzamiento se encolan en el mismo *stream*, CUDA respeta ese orden. El lanzamiento del kernel es asíncrono respecto al hilo del host. La CPU puede continuar con otras tareas mientras la GPU calcula. Las copias y el cómputo también pueden solaparse cuando las dependencias, la configuración y el hardware lo permiten. Como en MPI con las comunicaciones no bloqueantes, el programa debe respetar las dependencias y esperar a que los datos estén disponibles antes de usarlos. El coste de las transferencias puede limitar la aceleración, en especial cuando hay poco cálculo por cada dato transferido. [Guía de ejecución asíncrona de CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/asynchronous-execution.html)

### Orden y sincronización entre streams

Un **stream** es una cola de operaciones. Si A y B se encolan en ese orden en el mismo stream, B espera a que termine A. En streams distintos, dos kernels independientes pueden solaparse si la GPU admite ejecución concurrente y tiene recursos disponibles. Cuando un bloque termina puede liberar recursos para trabajo pendiente, incluso de otro kernel.

Si B depende de A y están en streams distintos, se puede registrar un evento después de A con `cudaEventRecord()` y hacer que el stream de B lo espere con `cudaStreamWaitEvent()`. Así se expresa la dependencia en la GPU. Si la CPU necesita esperar al trabajo previo de un stream, usa `cudaStreamSynchronize(stream)`. Para esperar el trabajo previo del dispositivo desde el host, usa `cudaDeviceSynchronize()` y comprueba su código de retorno. [Guía de ejecución asíncrona de CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/asynchronous-execution.html)

## Ejemplo · Suma de dos vectores

Queremos calcular `V3 = V1 + V2` para vectores de **20 millones de elementos**. En un bucle secuencial, un solo hilo recorre los índices.

```c
const int N = 20000000;

for (int i = 0; i < N; ++i) {
    V3[i] = V1[i] + V2[i];
}
```

Cada suma es independiente de las demás. En esta versión CUDA, cada hilo ejecuta el mismo kernel y usa su índice global para decidir qué elemento calcula. El calificador `__global__` identifica una función que se ejecuta en la GPU y que aquí se lanza desde el host.

```cuda
__global__ void add(int *V3, const int *V2, const int *V1, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;

    if (i < N) {
        V3[i] = V1[i] + V2[i];
    }
}
```

### Del índice del hilo al elemento del vector

Un lanzamiento crea una **rejilla** (*grid*) de bloques, y cada bloque contiene varios hilos. En una rejilla unidimensional, `blockIdx.x` identifica el bloque, `blockDim.x` indica cuántos hilos tiene cada bloque y `threadIdx.x` da la posición del hilo dentro del bloque. El producto `blockIdx.x * blockDim.x` encuentra el primer índice del bloque. Al sumarle `threadIdx.x` se obtiene el índice global.

| Variable | Qué indica |
| --- | --- |
| `threadIdx` | Posición del hilo dentro del bloque |
| `blockIdx` | Posición del bloque dentro de la rejilla |
| `blockDim` | Número de hilos por dimensión del bloque |
| `gridDim` | Número de bloques por dimensión de la rejilla |

Los índices empiezan en cero. Las cuatro variables tienen componentes `x`, `y` y `z`. Las dimensiones omitidas valen 1. Con 128 hilos por bloque, el hilo 5 del bloque 2 tiene índice global `2 * 128 + 5 = 261`. [Identificadores y dimensiones en CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/intro-to-cuda-cpp.html)

![Dos bloques reparten siete sumas. Cada hilo suma los valores de su columna y el hilo con índice 7 omite el acceso.](figuras_1_diciembre/suma_vectores.png)

En el dibujo, dos bloques de cuatro hilos cubren siete elementos. El último hilo obtiene el índice 7 y la condición `i < N` evita que acceda a los vectores. Para el ejemplo de 20 millones de elementos, un lanzamiento con 256 hilos por bloque requiere 78.125 bloques. La división redondeada hacia arriba también sirve para tamaños que dejan un bloque incompleto.

```cuda
// Los punteros d_V1, d_V2 y d_V3 apuntan a memoria de la GPU.
const int N = 20000000;
const int hilosPorBloque = 256;
const int bloques = (N + hilosPorBloque - 1) / hilosPorBloque;

add<<<bloques, hilosPorBloque>>>(d_V3, d_V2, d_V1, N);
```

### Mapeo en la GPU

Los hilos CUDA son unidades lógicas de trabajo y los núcleos son recursos físicos. En este ejemplo, los 20 millones de hilos corresponden a los elementos del vector. La GPU va asignando los bloques a los SM conforme hay recursos disponibles, por lo que un mismo SM puede ejecutar muchos bloques a lo largo del lanzamiento. [Modelo de programación CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/01-introduction/programming-model.html)

Cuando hay más bloques que los que pueden residir simultáneamente en los SM, los bloques pendientes se van ejecutando conforme se liberan recursos. Un mismo SM puede tener varios bloques activos a la vez. A diferencia de una región paralela de OpenMP, en este lanzamiento de CUDA se define de forma explícita cómo se agrupan los hilos en bloques y la GPU se encarga de asignarlos a los SM.

Dentro de cada SM, los hilos se agrupan en **warps** de 32 hilos. El SM puede alternar entre warps listos para ejecutar instrucciones. Así, los núcleos CUDA se reutilizan a lo largo del lanzamiento y un hilo puede avanzar sin tener un núcleo físico reservado durante toda la ejecución.

#### Tamaño de la rejilla y del bloque

En una rejilla unidimensional, el número total de hilos lanzados es el producto del número de bloques por el número de hilos de cada bloque. Para lanzar exactamente **20.000.000 de hilos**, dos configuraciones posibles son 40.000 bloques de 500 hilos y 20.000 bloques de 1.000 hilos, siempre que la GPU y el kernel admitan esas dimensiones.

La GPU impone límites al número de bloques por dimensión de la rejilla, al número de hilos por dimensión del bloque y al número total de hilos por bloque. Como referencia, muchas GPU CUDA admiten hasta 1.024 hilos por bloque. El tamaño de la rejilla determina cuántos hilos lanza el kernel. La capacidad de los SM y los recursos que usa el kernel determinan cuántos hilos pueden estar activos a la vez.

Para aprovechar la GPU conviene lanzar suficientes bloques para repartir el trabajo entre los SM y mantener suficientes warps activos para que el SM pueda avanzar con otros mientras alguno espera, por ejemplo, a que termine un acceso a memoria. El tamaño de bloque y los registros y la memoria compartida que usa el kernel influyen en cuántos bloques pueden residir a la vez en un SM. [Guía de programación CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)

## Arquitectura de memoria de la GPU

En el modelo con copias explícitas, el programa del host solicita las transferencias entre la memoria de la CPU y la de la GPU. El enlace depende del equipo. En el ejemplo anterior se usa PCIe. En sistemas compatibles, NVLink también puede conectar dispositivos, y NVSwitch permite interconectar varias GPU mediante NVLink.

| Espacio o modo de acceso | Uso en el kernel | Ejemplo |
| --- | --- | --- |
| **Memoria global** | Los hilos de todos los bloques pueden leer y escribir en ella. | El kernel de suma lee `V1` y `V2` y escribe `V3`. En el ejemplo, el host usa copias explícitas para intercambiar esos vectores con la GPU. |
| **Memoria constante** | El kernel puede leerla. El host puede cargar o actualizar su contenido mediante `cudaMemcpyToSymbol`. | La caché de constantes resulta especialmente útil si los hilos de un warp consultan la misma dirección. |
| **Acceso mediante texturas** | Las consultas a través de un objeto de textura son de solo lectura y usan una caché optimizada para la localidad espacial. | Los hilos pueden consultar píxeles cercanos al procesar una imagen. El objeto de textura referencia un recurso de memoria que el host configura. |

La memoria compartida tiene otro alcance. Los hilos de un mismo bloque la usan durante la ejecución del kernel, por ejemplo, para guardar temporalmente datos que van a reutilizar. [Guía de buenas prácticas de CUDA](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/#device-memory-spaces)

### Diagrama de acceso a memoria

El esquema representa una GPU discreta con copias explícitas. **L** significa lectura y **E** significa escritura. Las flechas desde el host representan operaciones solicitadas mediante la API de CUDA.

```mermaid
flowchart LR
    subgraph H["Host · CPU"]
        CPU["Programa del host y sus datos en RAM"]
    end

    subgraph D["Device · GPU"]
        direction TB
        G["Global"]
        C["Constante"]
        T["Recurso vinculado a una textura"]
        K["Hilos del kernel"]
        S["Compartida · una región por bloque"]
        R["Registros y memoria local · privados de cada hilo"]

        K -->|"L/E · todos los hilos"| G
        K -->|"L · todos los hilos"| C
        K -->|"L · mediante el objeto de textura"| T
        K -->|"L/E · hilos del mismo bloque"| S
        K -->|"L/E · solo el hilo propietario"| R
    end

    CPU -->|"Copias en ambos sentidos · cudaMemcpy"| G
    CPU -->|"Copia hacia o desde el símbolo"| C
    CPU -->|"Prepara el recurso y crea el objeto"| T
```

### Alcance y tiempo de vida

**Scope** indica qué hilos pueden acceder al mismo dato. **Lifetime** indica cuánto tiempo existe ese dato o recurso. La columna **Access** describe los permisos del kernel. **Location** y **Cached** se refieren a la ubicación y la caché en la GPU.

| Memory | Location | Cached | Access | Scope | Lifetime |
| --- | --- | --- | --- | --- | --- |
| Register | En el chip, en el SM | No aplica | L/E | Hilo propietario | Mientras se ejecuta el hilo |
| Local | Fuera del chip, en memoria del dispositivo | Sí, según la arquitectura | L/E | Hilo propietario | Mientras se ejecuta el hilo |
| Shared | En el chip, en el SM | No aplica | L/E | Hilos del mismo bloque | Mientras se ejecuta el bloque |
| Global | Fuera del chip, en memoria del dispositivo | Sí, según la arquitectura y el tipo de acceso | L/E | Hilos con acceso a la asignación | Hasta que se libera la asignación o se destruye el contexto |
| Constant | Memoria del dispositivo con caché en el chip | Sí, caché de constantes | L | Todos los hilos de la rejilla que pueden referenciar el símbolo | Vida del contexto CUDA en CUDA C++ |
| Texture | Normalmente en memoria del dispositivo, según el recurso vinculado | Sí, caché de texturas | L mediante el objeto de textura | Hilos con acceso al objeto | Mientras el objeto y el recurso vinculado sigan siendo válidos |

La memoria local es privada por su **alcance**, aunque sus datos residan fuera del chip. La memoria global, los símbolos constantes y los recursos de textura pueden reutilizarse en varios lanzamientos si siguen vigentes. [Espacios de memoria del dispositivo](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/#device-memory-spaces) · [Alcance y duración en CUDA C++](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html#gpu-device-memory-spaces)

### Reservas y punteros del host y del dispositivo

En el modelo con copias explícitas, el programa que se ejecuta en la CPU gestiona las reservas en ambos espacios. Puede usar `malloc` para reservar memoria en la RAM y `cudaMalloc` para reservar memoria global en la GPU. El host guarda ambos punteros en sus propias variables. Por ejemplo, `h_V1` apunta al vector de entrada en la RAM y `d_V1` apunta a una reserva distinta en la GPU. Tras copiar los datos con `cudaMemcpy`, ambas reservas contienen los mismos valores.

Al lanzar el kernel, el host pasa los punteros del dispositivo como argumentos. Así, cada hilo puede acceder a su elemento a partir de la dirección base de cada vector y del índice global del hilo. Cuando el resultado se necesita en la CPU, el host solicita la copia de vuelta. Una vez que las reservas dejan de usarse, el host las libera con `free` o `cudaFree`, según cómo se hayan reservado. [Memoria global en la guía de CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html#global-memory)

### Ejecución de la suma de vectores con copias explícitas

El diagrama usa dos millones de elementos. Este es el bucle secuencial de referencia.

```c
for (int i = 0; i < 2000000; ++i) {
    V3[i] = V2[i] + V1[i];
}
```

![Cinco pasos de la suma de vectores: la CPU reserva, solicita las copias y lanza el kernel; la GPU calcula. Acelerar compensa si el ahorro de cómputo supera el coste de reservar, copiar y lanzar.](figuras_1_diciembre/flujo_cuda_y_coste.png)

### Alternancia entre código secuencial y kernels paralelos

![El host ejecuta código secuencial, lanza un primer kernel paralelo en la GPU, continúa con otro tramo secuencial cuando está disponible el resultado y lanza un segundo kernel paralelo.](figuras_1_diciembre/alternancia_cpu_gpu.png)

El diagrama muestra un caso en el que el segundo tramo de CPU depende del primer kernel. El lanzamiento del kernel es asíncrono. Si hay trabajo independiente, la CPU puede realizarlo mientras la GPU calcula.

### Del software al hardware · Jerarquía CUDA y warps

![La rejilla se ejecuta en la GPU, cada bloque se asigna a un SM y el SM ejecuta las instrucciones de los hilos por warps de 32.](figuras_1_diciembre/jerarquia_y_warp.png)

Un **warp** agrupa 32 hilos del mismo bloque. El planificador del SM selecciona warps listos y emite una instrucción común para los hilos activos de cada warp, según el modelo **SIMT**. Si los hilos toman ramas distintas, cada rama se ejecuta con el subconjunto que le corresponde. Por ejemplo, un bloque unidimensional de 64 hilos se divide en dos warps, con los índices 0–31 y 32–63. Las unidades aritméticas del SM se reutilizan para ejecutar instrucciones de distintos warps. [Warps y SIMT en la guía de NVIDIA](https://docs.nvidia.com/cuda/cuda-programming-guide/01-introduction/programming-model.html#warps-and-simt)

#### Warps parciales, divergencia y ocupación

CUDA divide los hilos de cada bloque en warps de 32, redondeando hacia arriba. Un bloque de 48 hilos ocupa dos warps, uno completo y otro con 16 posiciones vacías. Con 100 hilos se necesitan cuatro warps y quedan 28 posiciones vacías. Es válido elegir un tamaño de bloque que no sea múltiplo de 32. Tamaños como 128 o 256 son puntos de partida para medir el rendimiento.

Si una condición como `threadIdx.x % 2 == 0` lleva a ramas diferentes a los hilos de un mismo warp, hay **divergencia**. Cuando ambas ramas requieren instrucciones distintas, pueden ejecutarse con máscaras diferentes, una por subconjunto de hilos. Desde Volta, la planificación independiente permite que los hilos de un warp progresen de forma más flexible. Cuando los participantes necesitan sincronizarse para intercambiar datos mediante memoria, se puede usar `__syncwarp(mask)` con una máscara coherente.

La **ocupación** es el cociente entre los **warps activos residentes en un SM** y el **máximo de warps activos que admite ese SM**. Por ejemplo, 24 warps residentes de un máximo de 48 equivalen al 50 %. Un SM puede alojar varios bloques a la vez. El máximo de bloques y warps, los registros por hilo y la memoria compartida por bloque limitan cuántos caben. Tener más warps residentes puede ayudar al SM a avanzar cuando unos esperan datos. Para saber si mejora el rendimiento real, hay que medir. [Guía de NVIDIA sobre bloques residentes y warps](https://docs.nvidia.com/cuda/cuda-programming-guide/03-advanced/advanced-kernel-programming.html) · [Guía de buenas prácticas sobre ocupación](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/#occupancy)

## Barreras en CUDA y OpenMP

| Mecanismo | Ámbito |
| --- | --- |
| `#pragma omp barrier` | Reúne al equipo OpenMP en el punto indicado |
| Final de `omp for` | Barrera implícita del equipo. `nowait` la elimina en ese bucle |
| `__syncthreads()` | Reúne a los hilos del bloque CUDA y hace visibles dentro del bloque sus accesos previos a memoria compartida y global |
| `__syncwarp(mask)` | Sincroniza los hilos del warp indicados por la máscara y ordena sus accesos a memoria |
| `cudaStreamSynchronize(stream)` | El hilo del host espera al trabajo previo del stream indicado |
| `cudaDeviceSynchronize()` | El hilo del host espera al trabajo previo del dispositivo |

En OpenMP, una barrera separa fases cuando algunos hilos necesitan datos escritos por otros. Por ejemplo, si un `omp for` rellena `a` y el siguiente lee `a[(i + 1) % N]`, conserva la barrera del primer bucle para que todos los datos estén listos. La barrera al final de la región `parallel` sigue existiendo aunque un bucle interno use `nowait`. [Especificación de OpenMP](https://www.openmp.org/specifications/)

En CUDA, coloca `__syncthreads()` en un punto que alcancen todos los hilos del bloque. En este ejemplo, los hilos que quedan fuera del vector en el último bloque escriben un cero en la memoria compartida y también pasan por la barrera.

```cuda
__global__ void leeVecino(const int *a, int *b, int N) {
    extern __shared__ int s[];
    const int t = threadIdx.x;
    const int i = blockIdx.x * blockDim.x + t;

    s[t] = (i < N) ? a[i] : 0;
    __syncthreads();

    if (i < N) {
        b[i] = s[(t + 1) % blockDim.x];
    }
}
```

El lanzamiento debe reservar `hilosPorBloque * sizeof(int)` bytes de memoria compartida dinámica como tercer parámetro. Una condición como `if (i < N)` alrededor de la barrera puede dejar hilos del último bloque fuera de ella. Para separar fases que dependen de resultados de **todos los bloques** en un lanzamiento convencional, usa dos kernels en el mismo stream. [Guía de escritura de kernels CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)

### Preguntas de repaso

- ¿Cuántos warps necesita un bloque de 100 hilos? **Cuatro**, con 28 posiciones vacías.
- ¿Qué indica `gridDim.x`? **El número de bloques** en la dimensión `x`.
- ¿Puede un SM alojar más de un bloque? **Sí**, si dispone de recursos y lo admiten sus límites.
- Si dos kernels dependientes se lanzan en streams distintos, ¿cómo se impone el orden? **Con un evento** registrado tras el primero y esperado por el stream del segundo.

## Indicaciones del profesor

- Héctor señaló que, a estas alturas, deberíamos saber implementar la suma de dos vectores tanto en MPI como en OpenMP.