La arquitectura de la gpu está dividida en multiprocesadores. y esto va a afectar al modelo de ejecución que vamos a ver hoy.
esa arquitectura interna de las gpus se va manteniendo en las diferentes familias que van incrementando las prestaciones.

la gpu se comporta como un "coprocesador" (acelerador) que recibe órdenes
no podemos acelerar una funcionalidad, sin previamente haber transferido datos

rt cores (ray tracing)

no todas las gpus son de procesamiento grafico. actualmente si tu tienes 4 tarjetas graficas conectadas a una cpu sin salida grafica evidentemente no se van a dedicar al procesamiento grafico. tambien existe la utilizacion termica de las tarjetas graficas. la salvajada que consumen está direccionado al acondicionamiento térmico. el acondicionamiento termico de las gpus es necesario (buen ventilamiento). las tarjetas graficas tienen acondicionamiento termico pasivo. con ventilacion o sin ventilacion.

la memoria compartida que existe en todos los multiprocesadores es relevante para (no sé que ha dicho aquí, rellénalo gpt con lo que es)


# modelo de computación híbrida (cpu + gpu) o heterógenea:
* host La CPU y su memoria (host memory)
* device la gpu y su memoria (device memory)

solo se ejecuta lo que se le ordena, por lo que siempre debemos de empezar la ejecución a través de la cpu (host). los conceptos que hemos visto hasta ahora en la asignatra nos los vamos a seguir encontrando.

de vez en cuando aceleramos determinados codigos computacionalmente costosos. en la gpu (device) lo que hacemos es ejecutar esos codigos computacionalmente costosos. es decir, liberamos completamente la cpu en ese momento.

la cpu y la gpu que son las herramientas host y device, cuando quiero que la gpuy procese los datos tenemos que primero enviarle los datos desde la cpu, igual que en mpi. todo ese procesamiento se mantiene en CUDA. la diferencia es que la CPU como tal no va a hacer nada. en mpi el root cordinaba y trabajaba, pero aquí únicamente lo usamos como comunicador.

## modelo de ejecución

empieza siempre en secuencial en el host, y aquí el host no va a procesar datos. únicamente va a ordenar y gestionar. lo va a gestionar todo. en un momento dado mandará un código que habrá que ejecutarse así : 1 hilo que se convierete en muchísimos hilos en device. el código siempre deberá de terminar en el host.

antes de ejecutar en la GPU hay que transferir los datos, de memoria CPU (host) a mi memoria de GPU (device). es deicr de host a device.

Se hará a través del PCI Bus de comunicaciones del sistema. Todas las comunicaciones son hoy el día un cuello de botella.

Cuando ya nos hemos asegurado de que la información está en la memoria del device, es cuando marco la ejecución, la lanzo, para el procesamiento de esos datos. Todos los conceptos se repiten y cuando vimos MPI vimos que habia las ufnciones tanto las asíncronas como las one-sided, eran funciones que nos permitían solapar las comunicaciones y computo. Por eso estamos diciendo aquí, que cuando estamos seguro que la información está en la memoria de device (DRAM). Y lo último tenemos uqe devolver la información a la memoria del host.


### Ejemplo:
Los GPUs son sistemas "manycores" o masivamente paralelos, que explotan el paralelismo de datos.

* Suma de vectores V3 = V2 + V1 siendo la dimensión de los mismos N=20.000.000

```c
for (int i = 0 ; i < 2000000 ; i++){
    V3[i] = V2[i] + V1[i]
}
```

HECTOR DICE QUE A ESTAS ALTURAS DEBEMOS DE SABER COMO SE SUMAN DOS VECTORES TANTO EN MPI COMO EN OPENMP.

¿Cómo divide el trabajo entre los elementos de procesamiento disponibles?

Nos preocupamos de cuantos datos tenemos que procesar / cuantas iteraciones tenemos que hacer.

En CUDA el código NO incluye "for" y se debe definir como una función (llamadas kernel) que se ejecutarán en la GPU, parecida a:

```c
__global__ void add(int *V3, int *V2, int *V1){
    V3[id_hilo] = V2[id_hilo] + V1[id_hilo];
}
```

Es evidente que el compilador que es único debe compilar código de host y código de device. Debemos de decirle que tiene que compilar para que sea ejecutado en ambos. Esto lo hacemos con los caracterizadores (ej: ``__global__``)

Como hacemos? Usamos identificadores de hilos. Por lo que, loq ue hacemos en las GPUs es: tengo que procesar 20 millones de datos, entonces generamos al menos 20 millones de hilos. si nos han dicho que hay mil cores, generamos siempre los hilos que tocan, y que se ejecutarán eficientemente en el device