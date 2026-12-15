La tarjetas gráficas que no siguen el estándar de nvidia siguen una estructura similar.

Existen herramientas de mayor alto nivel: OpenCL. La filosofía tanto de hardware como modelo de cómputo son similares.


Que tenemos que saber?
Evolución de la arquitectura de las GPUs. Habían aspectos que se mantenían siempre:
* la estructura interna basada en streaming multiprocesos.
* los streaming multiprocesos tenían algunas características comunes:
* * la existencia de los elementos de procesamiento que no son únicos porque van evolucionando (cuda cores, coma flotantes, doble precision)
* * elementos que comparten los cuda cores o los hilos que van a ser ejecutados en esos cuda cores.

Al principio solo habia unidades de doble precision. Concepto de que es el streaming multiprocesos, los cuda cores, etc.

Lo otro que tenemos que saber es la jerarquía de memoria que es importantísima. La jerarquía de memoria se basa fundamentalmente en lo mas cercano a los cudacores hasta lo mas lejano. Tenemos la memoria local (y el problema de eficiencia que hay que analizar), la memoria compartida y la memoria global (dos caracterizaciones de memoria: memoria constante y memoria de textura).

Hay que conocer la estructura.

Hay una memoria que es muy importante tanto para la eficiencia como el análisis del tiempo de ejecución: la memoria shared.

La memoria shared también pertenece solo al streaming multiprocesor. Para que nos sirve? Para compartir datos entre los hilos que son ejecutados en un mismo streaming multiprocesor.

Yo genero mucha cantidad de hilos: genero tantos hilos como elementos quiero procesar.

Conceptos de:

Inundacion: generar mucha mas cantidad de hilos que recursos de computacion tengo
> Para generar esa gran cantidad de hilos lanzo los codigos, que se llaman kernels, con un grid. Un grid determina el número de hilos pero se especifíca en dos parámetros: determinando el número de bloques de hilos y el número de hilos que tendrá cada uno de esos bloques. Porque lo determinamos así? Porque en el modelo de ejecución, cada bloque, independientemente del número de hilos que tenga, sera ejecutado si o si en un streaming multiproceso.

El modelo de ejecución es evidente que si tengo 8 SMP y 8 bloques, entonces la ejecución de los bloques se serializará: habrá bloques ya ejecutados y bloques pendiente de ser ejecutados. Los bloques se ejecutan secuencialmente.

Ocupación: 

Desde el punto de vista de una ejecucion dentro de SMP, el numero de hilos dentro de un bloque es superior al numero de recursos computaciones dentro de un SMP. Pero, tiene la capacidad de sincronizarse. Como organizan las GPUs la ejecucion de un bloque de hilos en un SMP? Con un warps (32 hilos). Si yo tengo un bloque de 320 hilos, significa que voy a tener 10 warps, perp pueden sincronizarse con una barrera (igual que en OpenMP).

El número de hilos en cada bloque debe ser múltiplo de warp. Existe restricción de eficiencia computacional.

Si necesitamos 1000000000 de hilos entonces por ejemplo podríamos tener que modificar el grid que comentabamos antes

`V2[r] -= V1[i]+V2[i]` 

```text
Blocks -> (3,2)
Threads -> (0,5,3)

Block -> dimension y = 3
Block -> dimension x = 2
Thread -> dimension y = 5
Thread -> dimension x = 3
```

Inicialmente trabajaremos con estructuras de 2 dimensiones para que se parezcan a los indices que empleamos en una matriz.

```Text
    0,       1,      2
0   0,0      0,1    0,2           
1   1,0      1,1    1,2   


    0,     1,   2
0   0      1    2           
1   3      4    5   
```

Si tengo que sumar 10000000000 tengo que generar al menos la misma cantidad de hilos y que cada hilo sume la misma cantidad de elementos.

Aparte de generar el kernel habrá que hacer unas cosas anterior y posteriormente.

Es lo mismo fundamentalmente que en MPI (tiene cierta similitud).

Extensiones básicas
* modificadores de funciones
* modificadores de variables (normalmente se guardan en memoria global)
* variables específicas de dimensionado (normalmente dependientes del grid que hemos generado)
* directiva para ejecución del kernel (ejecucion de una funcion con algunos parametros especiales de cuda)

## modificadores de funcion
`__global__` el que determina que el código que voy a poner a continuación tiene que ser compilado para ser ejecutado en una determinada gpu. (busca el porque)
`__device__` device es una funcion que es ejecutada desde el device y llamada desde el device.
`__host__`

la diferencia entre global y device es que global lo determina el kernel (llamada desde el host, es decir, la cpu). 

## modificadores de variables
`__device__` no se suele usar mucho
`__constant__`aquella zona mapeada en la memoria de la cpu del device con determinadas características que eran constantes y que se le asignaban mecanismos hardware (caché) para terminar su acceso
`__shared__` esa memoria compartida entre los hilos y perteneciente a los streaming multiprocesos. no es compartida a nivel global de la gpu, sino a nivel de los streaming multiprocesos.

## variables específicas
permiten identificar el grid que tenemos y con el que estamos trabajando.

El grid es el número de bloques que vamos a ejecutar en el kernel.

`dim3 gridDim` dimensiones del grid en bloques gridDim.y y gridDim.x
`dim3 blockDim` número de hilos por bloque. hay maximos y podriamos considerar que un valor maximo es 1024. (blockDim.z, blockDim.y, blockDim.x)
`dim3 blockIdx` indice del bloque een el grid (blockIdx.y, blockIdx.x)
`dim3 threadIdx` indice del hilo en el bloque (threadIdx.z, threadIdx.y, threadIdx.x)