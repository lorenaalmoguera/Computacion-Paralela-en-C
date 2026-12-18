# Para actualizar una variabla shared, si usaramos pragma omp ordered que ocurriría
La diferencia en los procesos de consistencia de memoria.
* critical ?¿ lo único que ordered los ordena. hay dos diferencias significativas: el ordered afecta a un for paralelo, donde una parte del cuerpo del for se hace de manera ordenada. por esa zona ordenada pasan evidentemente todos los procesos en orden pero con valor de iteración distinta. hay una pequeña diferencia con el critical donde por el critical pasan todos por la misma sección. yo me puedo plantear meter un ordenered en un for intensivo, pero un critical no me lo planteo nunca, porque el ordered está mejor diseñado para extraer el paralelismo de ese for.

# CUDA que tenemos que realmente saber para el examen
* diapositiva 10, todo lo que tiene un SM
* ahora hará resumen en clase

# Como pueden ser los ejercicios practicos teoricos
* los de colectivas de punto a punto a colectivas y viceversa
* trazas

# teoria mpi, openmp
* identifica este codigo que esta hecho con send y recv y dime a que funcion colectiva corresponde
* comunicaciones one-sided, comunicaciones asincrona
* trazas
* si yo te pregunto que significa runtime
* nos tocará elegir entre estátic y dinámic lo mas seguro.


si nos preguntan

`dim3 dimGrid(8,2) = 16 bloques`
`dim3 dimBlock(8,4,2) =`


a