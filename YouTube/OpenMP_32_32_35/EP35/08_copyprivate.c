/*
 * EP35 · Repartir un valor desde single
 * Enunciado: Haz que un único hilo asigne 100 a su variable privada y que todos reciban ese valor. Después, cada hilo suma su identificador.
 *
 * single lo ejecuta un solo hilo, que puede ser cualquiera. Al salir del bloque, copyprivate transmite su valor a las demás copias. Después cada hilo modifica la suya. Salen 100, 101, 102 y 103, en cualquier orden.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
 * omp_get_thread_num() devuelve el identificador del hilo en el equipo, desde 0.
 * #pragma omp introduce una directiva del compilador.
 * num_threads(4) solicita cuatro hilos. default(none) exige indicar cómo
 * se comparten los datos cuyo tratamiento no está predeterminado.
 */
#include <stdio.h>
#include <omp.h>


// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    int valor;
    // private reserva una copia por hilo. No le asigna un valor inicial.
    #pragma omp parallel num_threads(4) default(none) private(valor)
    {
        int id = omp_get_thread_num();
        // Solo uno asigna el valor. La barrera de single permite repartirlo.
        // copyprivate necesita esa sincronización y no admite nowait.
        #pragma omp single copyprivate(valor)
        {
            valor = 100;
            printf("Ejecuta single el hilo %d\n", id);
        }
        valor += id;
        printf("Hilo %d = %d\n", id, valor);
    }
    return 0;
}
