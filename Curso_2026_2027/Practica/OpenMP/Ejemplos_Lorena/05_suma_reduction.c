/*
 * EP35 · Sumar con reduction
 * Enunciado: Suma el mismo vector dejando que OpenMP reparta las iteraciones y combine los parciales.
 *
 * parallel for crea el equipo y reparte el trabajo. reduction(+:suma) crea acumuladores privados inicializados a cero y combina las aportaciones con el valor original de suma.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Preparamos el vector y ponemos la suma total a cero.
    int datos[100], suma = 0;

    // Guardamos en cada posición su índice, del 0 al 99.
    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    // Pedimos cuatro hilos que comparten el vector datos.
    // parallel for reparte las iteraciones entre los hilos.
    // Con reduction(+:suma), cada hilo empieza con una copia privada de suma a cero.
    #pragma omp parallel for num_threads(4) default(none) shared(datos) reduction(+:suma)
    for (int i = 0; i < 100; i++) {
        // Cada hilo acumula sus elementos en su propia copia de suma.
        suma += datos[i];
    }

    // Al terminar el bucle, OpenMP añade los parciales al valor inicial de suma.
    // Ya podemos mostrar el total sin combinar los resultados a mano.
    printf("Suma = %d\n", suma);
    return 0;
}
