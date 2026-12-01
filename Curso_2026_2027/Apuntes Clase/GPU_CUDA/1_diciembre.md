# CUDA · Arquitectura y modelo de ejecución

## Arquitectura de la GPU

Una GPU reúne varios **multiprocesadores de flujo** (*Streaming Multiprocessors*, SM). Cada bloque de hilos se asigna a un SM. Esta organización básica se mantiene entre distintas generaciones de GPU, aunque cambian el número de SM y los recursos de cada uno.

La GPU actúa como acelerador para tareas que pueden repartir su trabajo entre muchos hilos. Puede dedicarse a gráficos o a cómputo general sin tener una pantalla conectada. Algunas GPU incorporan unidades especializadas, como los **RT Cores** para el trazado de rayos. La refrigeración de una tarjeta puede ser pasiva, mediante un disipador, o activa, por ejemplo, con ventiladores.

### Memoria compartida y memoria global

Cada SM dispone de **memoria compartida** de baja latencia. Cuando un bloque la utiliza, recibe una región propia que sus hilos pueden usar para intercambiar datos y reutilizar valores. Por ejemplo, al procesar una tesela de una matriz, los hilos pueden cargar sus datos desde la memoria global y reutilizarlos varias veces desde la memoria compartida. Los hilos de todos los bloques pueden acceder a la **memoria global** de la GPU. [Guía de programación CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)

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

El lanzamiento del kernel es asíncrono respecto al hilo del host. La CPU puede continuar con otras tareas mientras la GPU calcula. Las copias y el cómputo también pueden solaparse cuando las dependencias, la configuración y el hardware lo permiten. Como en MPI con las comunicaciones no bloqueantes, el programa debe respetar las dependencias y esperar a que los datos estén disponibles antes de usarlos. El coste de las transferencias puede limitar la aceleración, en especial cuando hay poco cálculo por cada dato transferido. [Guía de ejecución asíncrona de CUDA](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/asynchronous-execution.html)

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


Cada bloque es ejecutado en un SM. El número de BLOQUES es al menos de miles o decenas de miles de bloques, y cada bloque debe ir en un multiprocesador. Se van a ejecutar varios bloques en cada multiprocesador. Aquí hay algo de secuencialización. Cuando nosotros estabamos en OpenMP, generabamos regiones paralelas y procesabamos dentro de ellas. Aquí, lo que tenemos es que cada multiprocesador gestionará bloque de hilos. Con lo cual, vamos a secuancializar la ejecución de los bloques / hilos. 

Lo que tenemos claro es que cada hilo se va a ejecutar en un solo cuda core. Esto seguro, en un cuda core no voy a tener dos hilos a la vez, ahora, un día después otro, después otro y después otro, eso si. Se secuencializa. Vmoas a tener mas hilos que bloques, y vamos a tener mas bloques que cudacores.


# Ejemplo

20.000.000 hilos = N bloques x M hilos

N = 40.000 y M = 500
N = 20.000 y M = 1000

Cumplir reglas que dependen de cada GPU:
* número máximo de bloques
* número máximo de hilos por bloque
* número máximo de hilos en la GPU

y otra regñlas que veremos más adelante.

IMPORTANTE: para obtener buenos resultados computacionales las GPUs necesitan estar ocupadas, es decir, ejecutar un número mínimo de hilos por bloque y de número de bloques.



## Indicaciones del profesor

- Héctor señaló que, a estas alturas, deberíamos saber implementar la suma de dos vectores tanto en MPI como en OpenMP.
