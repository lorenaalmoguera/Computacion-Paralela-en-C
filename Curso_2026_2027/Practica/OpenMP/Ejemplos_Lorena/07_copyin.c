/*
 * EP35 · Copiar el valor de entrada con copyin
 * Enunciado: Repite el ejercicio 06 añadiendo copyin(fp). Comprueba de dónde sale el 15 final.
 *
 * Volvemos al ejemplo del vídeo. La global empieza en 20 y el hilo inicial la cambia a 14 antes de entrar. copyin propaga el 14. Se obtienen 15, 16, 17 y 18. Fuera continúa el hilo 0 con su 15, incluso si el hilo 3 termina el último.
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

    // Al entrar en parallel, copyin(fp) copia el 14 del hilo 0 a los demás.
    // Todos empiezan con el mismo valor y cada uno conserva su propia copia.
    #pragma omp parallel num_threads(4) default(none) copyin(fp)
    {
        // Cada hilo consulta su identificador y guarda su valor de partida.
        int id = omp_get_thread_num();
        int antes = fp;

        // Cada hilo suma id + 1 a su copia. El hilo 2, por ejemplo, suma 3 y obtiene 17.
        fp += id + 1;

        // Mostramos el cambio de cada hilo. El orden de las líneas puede variar.
        printf("Hilo %d: %d -> %d\n", id, antes, fp);
    }

    // Fuera de parallel seguimos con la copia del hilo 0, que pasó de 14 a 15.
    // El resultado es 15 aunque otro hilo termine el último.
    printf("Fuera = %d\n", fp);
    return 0;
}
