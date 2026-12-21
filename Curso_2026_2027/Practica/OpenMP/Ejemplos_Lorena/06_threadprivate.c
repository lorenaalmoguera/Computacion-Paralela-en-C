/*
 * EP35 · Una variable global por hilo
 * Enunciado: Inicializa la global fp a 20. Antes de crear el equipo, cambia la copia del hilo inicial a 14. Dentro, suma id + 1 a cada copia.
 *
 * El hilo 0 parte de 14 y los demás de la inicialización global, 20. Los resultados por identificador son 15, 22, 23 y 24. Cada hilo escribe en su copia.
 */
#include <stdio.h>
#include <omp.h>

// Con threadprivate, cada hilo tiene su propia copia de fp, inicializada a 20.
int fp = 20;
#pragma omp threadprivate(fp)

int main(void)
{
    // Antes de entrar en parallel, solo cambiamos la copia del hilo inicial.
    fp = 14;

    // Pedimos cuatro hilos. El hilo 0 parte de 14 y los demás de 20.
    #pragma omp parallel num_threads(4) default(none)
    {
        // Cada hilo consulta su identificador y guarda el valor que tenía su copia.
        int id = omp_get_thread_num();
        int antes = fp;

        // Cada hilo suma id + 1 a su copia. Por ejemplo, el hilo 2 suma 3 y obtiene 23.
        fp += id + 1;

        // Mostramos el cambio de cada hilo. El orden de las líneas puede variar.
        printf("Hilo %d: %d -> %d\n", id, antes, fp);
    }

    // Fuera de parallel seguimos con la copia del hilo 0, que pasó de 14 a 15.
    printf("Fuera = %d\n", fp);
    return 0;
}
