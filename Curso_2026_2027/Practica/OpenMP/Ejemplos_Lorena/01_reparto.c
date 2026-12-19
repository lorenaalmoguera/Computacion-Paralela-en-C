/*
 * EP35 · Repartir ocho iteraciones
 * Enunciado: Guarda el identificador del hilo que procesa cada índice del 0 al 7. Usa bloques de una iteración y cuatro hilos.
 *
 * Cada iteración escribe en una posición diferente. Al imprimir después de la región vemos el reparto en orden de índice, aunque el orden de ejecución varíe.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
 * omp_get_thread_num() devuelve el identificador del hilo en el equipo, desde 0.
 * #pragma omp introduce una directiva del compilador.
 * num_threads(4) solicita cuatro hilos. default(none) exige indicar cómo
 * se comparten los datos cuyo tratamiento no está predeterminado.
 * shared permite que los hilos accedan al mismo objeto.
 */
#include <stdio.h>
#include <omp.h>


// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    int hilo[8];

    // parallel forma el equipo y for reparte las ocho iteraciones.
    // static, 1 asigna una iteración por turno. El índice i es privado.
    #pragma omp parallel for num_threads(4) default(none) shared(hilo) schedule(static, 1)
    for (int i = 0; i < 8; i++) {
        hilo[i] = omp_get_thread_num();
    }

    printf("Hilos =");
    for (int i = 0; i < 8; i++) {
        printf(" %d", hilo[i]);
    }
    printf("\n");
    return 0;
}
