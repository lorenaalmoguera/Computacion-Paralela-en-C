/*
 * EP35 · Repartir ocho iteraciones
 * Enunciado: Guarda el identificador del hilo que procesa cada índice del 0 al 7. Usa bloques de una iteración y cuatro hilos.
 *
 * Cada iteración escribe en una posición diferente. Al imprimir después de la región vemos el reparto en orden de índice, aunque el orden de ejecución varíe.
 */
#include <stdio.h>
#include <omp.h>


// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    int hilo[13];

    // parallel forma el equipo y for reparte las ocho iteraciones.
    // static, 1 asigna una iteración por turno. El índice i es privado.
    #pragma omp parallel for num_threads(4) default(none) shared(hilo) schedule(static, 3)
    for (int i = 0; i < 12; i++) {
        hilo[i] = omp_get_thread_num();
    }
    printf("Hilos =");
    for (int i = 0; i < 12; i++) {
        printf(" %d", hilo[i]);
    }
    printf("\n");
    return 0;
}
