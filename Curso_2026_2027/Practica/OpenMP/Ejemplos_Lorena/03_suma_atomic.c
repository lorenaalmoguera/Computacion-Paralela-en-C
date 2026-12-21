/*
 * EP35 · Sumar con atomic
 * Enunciado: Reparte los 100 elementos con parallel for y protege cada suma mediante atomic.
 *
 * La expresión suma += datos[i] lee, suma y escribe. Dos hilos podrían leer el mismo valor y perder una actualización. atomic protege esa actualización. Se ejecuta 100 veces.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Preparamos el vector y ponemos la suma a cero.
    int datos[100], suma = 0;

    // Guardamos en cada posición su índice, del 0 al 99.
    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    // Pedimos cuatro hilos. Todos comparten el vector y la suma.
    // Con parallel for, OpenMP reparte las iteraciones y cada hilo tiene su propia i.
    #pragma omp parallel for num_threads(4) default(none) shared(datos, suma)
    for (int i = 0; i < 100; i++) {
        // Cada hilo añade su elemento directamente a la suma compartida.
        // atomic protege esta actualización para que no se pierda ninguna suma.
        #pragma omp atomic
        suma += datos[i];
    }

    // Al salir de parallel for, todos los hilos han terminado de sumar.
    // Mostramos el resultado una sola vez.
    printf("Suma = %d\n", suma);
    return 0;
}
